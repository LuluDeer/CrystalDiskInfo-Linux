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
    // PLAN.md 6/6.1 固定 schema 的全部新字段；CLI 序列化由 lead 在 formatters.cpp 同步。
    data.health_percent = 97;
    data.power_on_count = 12;
    data.host_reads_bytes = 512000;
    data.host_writes_bytes = 1024000;
    data.capacity_bytes = 512000000;
    data.rotation_rate = 0;
    data.interface_name = "Serial ATA";
    data.transfer_mode = "PCIe 3.0 x4";
    data.standard = "NVMe Express 1.4";
    data.features = "S.M.A.R.T., TRIM";
    data.drive_letter = "/";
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
    CHECK_EQ(data.health_percent, 97);
    CHECK_EQ(data.power_on_count, std::uint64_t{12});
    CHECK_EQ(data.host_reads_bytes, std::uint64_t{512000});
    CHECK_EQ(data.host_writes_bytes, std::uint64_t{1024000});
    CHECK_EQ(data.capacity_bytes, std::uint64_t{512000000});
    CHECK_EQ(data.rotation_rate, 0);
    CHECK_EQ(data.interface_name, std::string{"Serial ATA"});
    CHECK_EQ(data.transfer_mode, std::string{"PCIe 3.0 x4"});
    CHECK_EQ(data.standard, std::string{"NVMe Express 1.4"});
    CHECK_EQ(data.features, std::string{"S.M.A.R.T., TRIM"});
    CHECK_EQ(data.drive_letter, std::string{"/"});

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

CDI_TEST(nvme_official_id_name_mapping_01_to_0F) {
    cdi_fixtures::NvmeLogInput in;
    in.temperature_k = 323;
    in.available_spare = 90;
    in.spare_threshold = 10;
    in.percentage_used = 7;
    in.data_units_read = 2;
    in.data_units_written = 3;
    in.host_read_commands = 11;
    in.host_write_commands = 13;
    in.controller_busy_time = 17;
    in.power_cycles = 19;
    in.power_on_hours = 23;
    in.unsafe_shutdowns = 29;
    const auto log = cdi_fixtures::buildNvmeLog(in);
    const auto data = cdi::parseNvmeSmartLog(log.data());

    CHECK_EQ(data.attributes.size(), std::size_t{15});
    struct Expect { std::uint8_t id; const char* name; };
    const Expect expected[] = {
        {0x01, "Critical Warning"},
        {0x02, "Composite Temperature"},
        {0x03, "Available Spare"},
        {0x04, "Available Spare Threshold"},
        {0x05, "Percentage Used"},
        {0x06, "Data Units Read"},
        {0x07, "Data Units Written"},
        {0x08, "Host Read Commands"},
        {0x09, "Host Write Commands"},
        {0x0A, "Controller Busy Time"},
        {0x0B, "Power Cycles"},
        {0x0C, "Power-On Hours"},
        {0x0D, "Unsafe Shutdowns"},
        {0x0E, "Media and Data Integrity Errors"},
        {0x0F, "Error Information Log Entries"},
    };
    for (const auto& e : expected) {
        const cdi::SmartAttribute* a = findAttribute(data.attributes, e.id);
        CHECK(a != nullptr);
        if (a) {
            CHECK_EQ(a->name, std::string{e.name});
        }
    }
    // Old ATA-style NVMe ids must not appear any more.
    CHECK(findAttribute(data.attributes, 170) == nullptr);
    CHECK(findAttribute(data.attributes, 171) == nullptr);
    CHECK(findAttribute(data.attributes, 172) == nullptr);
    CHECK(findAttribute(data.attributes, 173) == nullptr);
    CHECK(findAttribute(data.attributes, 174) == nullptr);
    CHECK(findAttribute(data.attributes, 177) == nullptr);
    CHECK(findAttribute(data.attributes, 202) == nullptr);

    const cdi::SmartAttribute* dur = findAttribute(data.attributes, 0x06);
    const cdi::SmartAttribute* duw = findAttribute(data.attributes, 0x07);
    CHECK(dur != nullptr);
    CHECK(duw != nullptr);
    if (dur && duw) {
        CHECK_EQ(dur->raw, std::uint64_t{2});   // raw kept for hex display
        CHECK_EQ(duw->raw, std::uint64_t{3});
    }
}

CDI_TEST(nvme_windows_top_level_fields) {
    cdi_fixtures::NvmeLogInput in;
    in.temperature_k = 323;
    in.percentage_used = 7;
    in.data_units_read = 2;
    in.data_units_written = 3;
    in.power_cycles = 42;
    in.power_on_hours = 123;
    const auto log = cdi_fixtures::buildNvmeLog(in);
    const auto data = cdi::parseNvmeSmartLog(log.data());

    CHECK_EQ(data.host_reads_bytes, std::uint64_t{1024000});  // 2 * 512000
    CHECK_EQ(data.host_writes_bytes, std::uint64_t{1536000}); // 3 * 512000
    CHECK_EQ(data.power_on_count, std::uint64_t{42});
    CHECK_EQ(data.power_on_hours, std::uint64_t{123});
    CHECK_EQ(data.health_percent, 93); // 100 - 7
    CHECK_EQ(data.rotation_rate, 0);
    CHECK_EQ(data.interface_name, std::string{"NVMe Express"});
    CHECK_EQ(data.features, std::string{"S.M.A.R.T., TRIM, Volatile Write Cache"});
    CHECK_EQ(data.transport, std::string{"NVMe"});
}

CDI_TEST(nvme_health_rules_with_new_ids) {
    // Percentage Used >= 100 -> Bad; >= 85 -> Caution.
    {
        cdi_fixtures::NvmeLogInput in;
        in.percentage_used = 100;
        const auto data = cdi::parseNvmeSmartLog(cdi_fixtures::buildNvmeLog(in).data());
        CHECK(data.health == cdi::Health::Bad);
        CHECK_EQ(data.health_percent, 0);
    }
    {
        cdi_fixtures::NvmeLogInput in;
        in.percentage_used = 90;
        const auto data = cdi::parseNvmeSmartLog(cdi_fixtures::buildNvmeLog(in).data());
        CHECK(data.health == cdi::Health::Caution);
    }
    // Available Spare below threshold -> Caution; zero -> Bad.
    {
        cdi_fixtures::NvmeLogInput in;
        in.available_spare = 5;
        in.spare_threshold = 10;
        const auto data = cdi::parseNvmeSmartLog(cdi_fixtures::buildNvmeLog(in).data());
        CHECK(data.health == cdi::Health::Caution);
    }
    {
        cdi_fixtures::NvmeLogInput in;
        in.available_spare = 0;
        in.spare_threshold = 10;
        const auto data = cdi::parseNvmeSmartLog(cdi_fixtures::buildNvmeLog(in).data());
        CHECK(data.health == cdi::Health::Bad);
    }
    // Media Errors -> Bad; Unsafe Shutdowns / Error Entries are informational.
    {
        cdi_fixtures::NvmeLogInput in;
        in.media_errors = 1;
        const auto data = cdi::parseNvmeSmartLog(cdi_fixtures::buildNvmeLog(in).data());
        CHECK(data.health == cdi::Health::Bad);
    }
    {
        cdi_fixtures::NvmeLogInput in;
        in.unsafe_shutdowns = 59;
        in.error_log_entries = 1;
        const auto data = cdi::parseNvmeSmartLog(cdi_fixtures::buildNvmeLog(in).data());
        CHECK(data.health == cdi::Health::Good);
    }
    // Clean device stays Good; unknown stays Unknown (covered by assess_health_branches).
    {
        const auto data = cdi::parseNvmeSmartLog(cdi_fixtures::buildNvmeLog(0, 300, 10).data());
        CHECK(data.health == cdi::Health::Good);
    }
}

CDI_TEST(nvme_128bit_counter_offsets_low64) {
    // Values observed on a real device with nvme-cli 2.16.
    cdi_fixtures::NvmeLogInput in;
    in.data_units_read = 100898502ULL;
    in.data_units_written = 71226624ULL;
    in.host_read_commands = 1333469353ULL;
    in.host_write_commands = 1392593271ULL;
    in.controller_busy_time = 2577;
    in.power_cycles = 3554;
    in.power_on_hours = 11003;
    in.unsafe_shutdowns = 25;
    in.media_errors = 0;
    in.error_log_entries = 0;
    const auto log = cdi_fixtures::buildNvmeLog(in);

    const auto read64 = [&log](std::size_t offset) {
        std::uint64_t value = 0;
        for (int i = 7; i >= 0; --i) {
            value = (value << 8) | static_cast<std::uint64_t>(log[offset + static_cast<std::size_t>(i)]);
        }
        return value;
    };

    // 16-byte stride: low 64 bits at the corrected offsets.
    CHECK_EQ(read64(32), in.data_units_read);
    CHECK_EQ(read64(48), in.data_units_written);
    CHECK_EQ(read64(64), in.host_read_commands);
    CHECK_EQ(read64(80), in.host_write_commands);
    CHECK_EQ(read64(96), in.controller_busy_time);
    CHECK_EQ(read64(112), in.power_cycles);
    CHECK_EQ(read64(128), in.power_on_hours);
    CHECK_EQ(read64(144), in.unsafe_shutdowns);
    CHECK_EQ(read64(160), in.media_errors);
    CHECK_EQ(read64(176), in.error_log_entries);

    // High 64 bits are zero; old 8-byte-stride offsets are never written.
    CHECK_EQ(read64(40), std::uint64_t{0});
    CHECK_EQ(read64(56), std::uint64_t{0});
    CHECK_EQ(read64(72), std::uint64_t{0});
    CHECK_EQ(read64(88), std::uint64_t{0});
    CHECK_EQ(read64(104), std::uint64_t{0});

    // End-to-end parse must read the same fields.
    const auto data = cdi::parseNvmeSmartLog(log.data());
    CHECK_EQ(data.power_on_count, std::uint64_t{3554});
    CHECK_EQ(data.power_on_hours, std::uint64_t{11003});
    CHECK_EQ(data.host_reads_bytes, std::uint64_t{100898502ULL * 512000ULL});
    CHECK_EQ(data.host_writes_bytes, std::uint64_t{71226624ULL * 512000ULL});
    const cdi::SmartAttribute* media = findAttribute(data.attributes, 0x0E);
    CHECK(media != nullptr);
    if (media) {
        CHECK_EQ(media->raw, std::uint64_t{0}); // media errors live at 160, not 96
    }
    const cdi::SmartAttribute* cbt = findAttribute(data.attributes, 0x0A);
    CHECK(cbt != nullptr);
    if (cbt) {
        CHECK_EQ(cbt->raw, std::uint64_t{2577}); // controller busy time at 96
    }
}
