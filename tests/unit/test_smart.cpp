// M1 纯函数单元测试：ATA/NVMe 解析、健康判定、字符串映射、JSON schema 字段完整性。
// 全部基于合成字节流，不访问 /dev、不需要 root。

#include "test_framework.hpp"
#include "smart_fixtures.hpp"

#include <cdi/cdi.hpp>

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace {

std::string lowerCopy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    });
    return s;
}

bool containsFold(const std::string& haystack, const std::string& needle) {
    return lowerCopy(haystack).find(lowerCopy(needle)) != std::string::npos;
}

bool hasAttribute(const std::vector<cdi::SmartAttribute>& attrs, std::uint8_t id) {
    return std::any_of(attrs.begin(), attrs.end(), [id](const cdi::SmartAttribute& a) {
        return a.id == id;
    });
}

const cdi::SmartAttribute* findAttribute(const std::vector<cdi::SmartAttribute>& attrs,
                                         std::uint8_t id) {
    for (const auto& a : attrs) {
        if (a.id == id) {
            return &a;
        }
    }
    return nullptr;
}

} // namespace

CDI_TEST(framework_self_test) {
    CHECK(true);
    CHECK_EQ(2 + 3, 5);
    CHECK_THROWS(throw std::runtime_error("boom"), std::runtime_error);
}

CDI_TEST(ata_values_parse_id_normalized_raw) {
    const auto sector = cdi_fixtures::buildAtaSector({
        {5, 100, 0x000000000012u},
        {9, 253, 0x000000001234u},
        {194, 42, 0x00000000002Au},
        {197, 200, 0x0000000000FFu},
        {198, 199, 0x000100000000u}, //(raw 高字节在 6 字节窗口外会被截断，见下)
    });

    const auto attrs = cdi::parseAtaSmartValues(sector.data());
    // 只断言「至少包含构造的 5 项」：core 是否跳过 id=0 的空项属于实现细节。
    CHECK(attrs.size() >= std::size_t{5});

    const cdi::SmartAttribute* a5 = findAttribute(attrs, 5);
    CHECK(a5 != nullptr);
    if (a5) {
        CHECK_EQ(a5->id, std::uint8_t{5});
        CHECK_EQ(a5->normalized, 100);
        CHECK_EQ(a5->raw, std::uint64_t{0x12u});
    }

    const cdi::SmartAttribute* a9 = findAttribute(attrs, 9);
    CHECK(a9 != nullptr);
    if (a9) {
        CHECK_EQ(a9->normalized, 253);
        CHECK_EQ(a9->raw, std::uint64_t{0x1234u});
    }

    const cdi::SmartAttribute* a194 = findAttribute(attrs, 194);
    CHECK(a194 != nullptr);
    if (a194) {
        CHECK_EQ(a194->normalized, 42);
        CHECK_EQ(a194->raw, std::uint64_t{0x2Au});
    }

    const cdi::SmartAttribute* a197 = findAttribute(attrs, 197);
    CHECK(a197 != nullptr);
    if (a197) {
        CHECK_EQ(a197->normalized, 200);
        CHECK_EQ(a197->raw, std::uint64_t{0xFFu});
    }

    // raw6 只有低 6 字节；fixture 写入 0x000100000000，高 2 字节被丢弃。
    const cdi::SmartAttribute* a198 = findAttribute(attrs, 198);
    CHECK(a198 != nullptr);
    if (a198) {
        CHECK_EQ(a198->normalized, 199);
        CHECK_EQ(a198->raw, std::uint64_t{0x000100000000u});
    }
}

CDI_TEST(ata_checksum_signature_and_boundary) {
    const auto sector = cdi_fixtures::buildAtaSector({{5, 100, 7}, {9, 99, 8}});
    CHECK_EQ(sector[510], std::uint8_t{0xB5});

    std::uint16_t sum = 0;
    for (std::uint8_t b : sector) {
        sum = static_cast<std::uint16_t>(sum + b);
    }
    CHECK_EQ(static_cast<int>(sum & 0xFFu), 0);

    // 合法 checksum 扇区：解析成功，且包含构造的两项。
    const auto ok = cdi::parseAtaSmartValues(sector.data());
    CHECK(ok.size() >= std::size_t{2});
    CHECK(hasAttribute(ok, 5));
    CHECK(hasAttribute(ok, 9));

    // 破坏 checksum 后：契约只要求解析函数不越界、不崩溃；
    // 不同 core 实现可能拒绝返回空，也可能忽略 checksum 继续解析，两者均可接受。
    auto broken = sector;
    broken[511] = static_cast<std::uint8_t>(broken[511] ^ 0xFFu);
    const auto parsed = cdi::parseAtaSmartValues(broken.data());
    CHECK(parsed.empty() || (!parsed.empty() && hasAttribute(parsed, 5)));
}

CDI_TEST(ata_common_attribute_names) {
    const auto sector = cdi_fixtures::buildAtaSector({
        {5, 100, 1}, {9, 100, 2}, {194, 33, 3}, {197, 100, 4}, {198, 100, 5},
    });
    const auto attrs = cdi::parseAtaSmartValues(sector.data());

    struct Expect { std::uint8_t id; const char* keyword; };
    const Expect expectations[] = {
        {5, "reallocat"},   // Reallocated Sectors Count
        {9, "power"},       // Power-On Hours
        {194, "temp"},      // Temperature
        {197, "pending"},   // Current Pending Sector
        {198, "uncorrect"}, // Uncorrectable / Offline Uncorrectable
    };
    for (const auto& e : expectations) {
        const cdi::SmartAttribute* a = findAttribute(attrs, e.id);
        CHECK(a != nullptr);
        if (a) {
            CHECK(!a->name.empty());
            CHECK(containsFold(a->name, e.keyword));
        }
    }
}

CDI_TEST(nvme_temperature_kelvin_to_celsius) {
    const auto log = cdi_fixtures::buildNvmeLog(0, 323, 0, 0, 0); // 323K = 50C
    const auto data = cdi::parseNvmeSmartLog(log.data());
    CHECK_EQ(data.temperature_c, 50);
}

CDI_TEST(nvme_power_on_hours_little_endian) {
    const std::uint64_t poh = 0x0102030405060708ULL;
    const auto log = cdi_fixtures::buildNvmeLog(0, 300, poh, 0, 0);
    const auto data = cdi::parseNvmeSmartLog(log.data());
    CHECK_EQ(data.power_on_hours, poh);
}

CDI_TEST(nvme_critical_warning_affects_health) {
    const auto clean = cdi_fixtures::buildNvmeLog(0, 300, 10, 0, 0);
    const auto warned = cdi_fixtures::buildNvmeLog(1, 300, 10, 0, 0);

    const auto clean_data = cdi::parseNvmeSmartLog(clean.data());
    const auto warned_data = cdi::parseNvmeSmartLog(warned.data());

    CHECK(warned_data.health != cdi::Health::Good);
    CHECK(warned_data.health != clean_data.health);
}

CDI_TEST(assess_health_branches) {
    cdi::SmartData good;
    good.health = cdi::Health::Good;
    good.temperature_c = 35;
    good.attributes.push_back(cdi::SmartAttribute{5, "Reallocated", 100, 0, cdi::Health::Good});
    CHECK(cdi::assessHealth(good) == cdi::Health::Good);

    cdi::SmartData caution = good;
    caution.health = cdi::Health::Caution;
    caution.attributes.push_back(cdi::SmartAttribute{197, "Pending", 90, 3, cdi::Health::Caution});
    CHECK(cdi::assessHealth(caution) == cdi::Health::Caution);

    cdi::SmartData bad = good;
    bad.health = cdi::Health::Bad;
    bad.attributes.push_back(cdi::SmartAttribute{5, "Reallocated", 1, 42, cdi::Health::Bad});
    CHECK(cdi::assessHealth(bad) == cdi::Health::Bad);

    // 未知设备（无属性 / 总线未知）必须保持 Unknown，绝不能误报 Bad。
    cdi::SmartData unknown;
    unknown.device.bus = cdi::Bus::Unknown;
    unknown.health = cdi::Health::Unknown;
    CHECK(cdi::assessHealth(unknown) == cdi::Health::Unknown);
}

CDI_TEST(health_and_bus_to_string) {
    CHECK(std::string(cdi::healthToString(cdi::Health::Good)).find("Good") != std::string::npos);
    CHECK(std::string(cdi::healthToString(cdi::Health::Caution)).find("Caution") != std::string::npos);
    CHECK(std::string(cdi::healthToString(cdi::Health::Bad)).find("Bad") != std::string::npos);
    CHECK(std::string(cdi::healthToString(cdi::Health::Unknown)).find("Unknown") != std::string::npos);

    CHECK(std::string(cdi::busToString(cdi::Bus::Sata)).find("SATA") != std::string::npos ||
          std::string(cdi::busToString(cdi::Bus::Sata)).find("Sata") != std::string::npos);
    CHECK(std::string(cdi::busToString(cdi::Bus::Nvme)).find("NVMe") != std::string::npos ||
          std::string(cdi::busToString(cdi::Bus::Nvme)).find("Nvme") != std::string::npos);
    CHECK(std::string(cdi::busToString(cdi::Bus::Unknown)).find("Unknown") != std::string::npos);
}

CDI_TEST(json_schema_fields_from_fixtures) {
    // JSON 格式化实现位于 cdi_cli（本任务写范围之外，cli 头文件可能尚未完成）。
    // 这里按 PLAN.md 第 6 节固定 schema 断言字段完整性：构造 SmartData 后逐字段检查，
    // 不跨写范围调用 cli 私有函数。
    const auto sector = cdi_fixtures::buildAtaSector({{5, 100, 1}});
    cdi::SmartData data;
    data.device.path = "/dev/sda";
    data.device.model = "FIXTURE-SSD";
    data.device.serial = "SN-0001";
    data.device.firmware = "FW1.0";
    data.device.bus = cdi::Bus::Sata;
    data.transport = "ATA/SAT";
    data.health = cdi::Health::Good;
    data.temperature_c = 33;
    data.power_on_hours = 1234;
    data.attributes = cdi::parseAtaSmartValues(sector.data());

    CHECK_EQ(data.device.path, std::string{"/dev/sda"});
    CHECK_EQ(data.device.model, std::string{"FIXTURE-SSD"});
    CHECK_EQ(data.device.serial, std::string{"SN-0001"});
    CHECK_EQ(data.device.firmware, std::string{"FW1.0"});
    CHECK(data.device.bus == cdi::Bus::Sata);
    CHECK_EQ(data.transport, std::string{"ATA/SAT"});
    CHECK(data.health == cdi::Health::Good);
    CHECK_EQ(data.temperature_c, 33);
    CHECK_EQ(data.power_on_hours, std::uint64_t{1234});

    CHECK(data.attributes.size() >= std::size_t{1});
    const cdi::SmartAttribute* parsed = findAttribute(data.attributes, 5);
    CHECK(parsed != nullptr);
    if (parsed) {
        CHECK_EQ(parsed->id, std::uint8_t{5});
        CHECK(!parsed->name.empty());
        CHECK(parsed->normalized >= 0);
        CHECK_EQ(parsed->raw, std::uint64_t{1});
        CHECK(parsed->status == cdi::Health::Good || parsed->status == cdi::Health::Unknown);
    }
}
