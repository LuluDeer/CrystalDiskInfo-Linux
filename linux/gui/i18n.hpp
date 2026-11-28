#pragma once

// Lightweight runtime i18n for the Qt Widgets front-end.
//
// No .qm files, no Qt linguistic system: a small explicit string table keeps
// the GUI dependency set at QtCore / QtGui / QtWidgets and makes language
// switching instant. Every UI string goes through cdi_gui::i18n::tr().
//
// QEvent::LanguageChange is dispatched to all top-level widgets (and their
// children); each window retranslates itself in changeEvent().

#include <QApplication>
#include <QCoreApplication>
#include <QEvent>
#include <QSettings>
#include <QString>
#include <QWidget>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <cdi/cdi.hpp>   // core data types (Health / Bus / SmartData)

#include "qt_compat.hpp"

namespace cdi_gui {
namespace i18n {

enum class Language {
    English = 0,
    Chinese,
    Japanese,
    Korean,
    German,
    French,
    Spanish,
    Russian,
    Portuguese,
    ChineseTraditional,
    Count
};

inline constexpr std::size_t kLanguageCount = static_cast<std::size_t>(Language::Count);

enum class Key {
    AppTitle,
    MenuFile, MenuDisk, MenuHelp, MenuLanguage,
    ActRefresh, ActSettings, ActExit, ActDetails, ActPrevDisk, ActNextDisk,
    ActPermissionHelp, ActRunAsRoot, ActAbout, ActGitHub, ActProjectDocs,
    TipRefresh, TipSettings, TipDetails, TipPrevDisk, TipNextDisk,
    TipPermissionHelp, TipRunAsRoot, TipGitHub, TipProjectDocs,
    OpenUrlTitle, OpenUrlFail,
    LangEnglish, LangChinese, LangJapanese, LangKorean, LangGerman,
    LangFrench, LangSpanish, LangRussian, LangPortuguese, LangChineseTraditional,
    StatusReady, StatusDisksFound, StatusReadFailed, StatusSelected,
    HealthGood, HealthCaution, HealthBad, HealthUnknown,
    BusSata, BusNvme, BusUsb, BusSas, BusUnknown,
    NA, NoDisks, NoDisksHint,
    LabelFirmware, LabelSerial, LabelInterface, LabelTransferMode,
    LabelPath, LabelHealthStatus, LabelTemperature,
    Capacity, Life, LifePercent, TotalHostReads, TotalHostWrites,
    RotationRate, SsdText, PowerOnCount, PowerOnHours,
    DriveLetter, Standard, Features,
    UnitGB, UnitTB, ExactBytes, ByteDetails,
    RpmText, HoursText, HoursDaysText, TemperatureValue,
    DetailTitle, DetailNoAttributes,
    TableId, TableAttributeName, TableCurrent, TableWorst, TableThreshold,
    TableRawValues, TableStatus,
    NvmeCriticalWarning, NvmeCompositeTemperature, NvmeAvailableSpare,
    NvmeAvailableSpareThreshold, NvmePercentageUsed, NvmeDataUnitsRead,
    NvmeDataUnitsWritten, NvmeHostReadCommands, NvmeHostWriteCommands,
    NvmeControllerBusyTime, NvmePowerCycles, NvmePowerOnHours,
    NvmeUnsafeShutdowns, NvmeMediaDataIntegrityErrors, NvmeErrorLogEntries,
    UnavailableTooltip, NotApplicableDash, NvmeAtaFieldsTooltip,
    SettingsTitle, LabelRefreshInterval, LabelTheme, LabelLanguage,
    SettingsNote, StyleFusion, StyleSystem, BtnOk, BtnCancel,
    AboutTitle, AboutText,
    PermissionTitle, PermissionText,
    RootTitle, RootFail,
    KeyCount
};

struct Entry {
    const char* text[kLanguageCount];
};

#define CDI_I18N(en, zh, ja, ko, de, fr, es, ru, pt, zhtw) \
    { { en, zh, ja, ko, de, fr, es, ru, pt, zhtw } }

inline const Entry& entry(Key key)
{
    static constexpr Entry kEntries[] = {
        CDI_I18N("CrystalDiskInfo Linux", "CrystalDiskInfo Linux", "CrystalDiskInfo Linux",
                 "CrystalDiskInfo Linux", "CrystalDiskInfo Linux", "CrystalDiskInfo Linux",
                 "CrystalDiskInfo Linux", "CrystalDiskInfo Linux", "CrystalDiskInfo Linux",
                 "CrystalDiskInfo Linux"),                                          // AppTitle
        CDI_I18N("&File", "文件(&F)", "ファイル(&F)", "파일(&F)", "&Datei", "&Fichier",
                 "&Archivo", "&Файл", "&Arquivo", "檔案(&F)"),                       // MenuFile
        CDI_I18N("&Disk", "磁盘(&D)", "ディスク(&D)", "디스크(&D)", "&Datenträger", "&Disque",
                 "&Disco", "&Диск", "&Disco", "磁碟(&D)"),                          // MenuDisk
        CDI_I18N("&Help", "帮助(&H)", "ヘルプ(&H)", "도움말(&H)", "&Hilfe", "&Aide",
                 "&Ayuda", "&Справка", "&Ajuda", "說明(&H)"),                       // MenuHelp
        CDI_I18N("&Language", "语言(&L)", "言語(&L)", "언어(&L)", "&Sprache", "&Langue",
                 "&Idioma", "&Язык", "&Idioma", "語言(&L)"),                         // MenuLanguage
        CDI_I18N("&Refresh SMART data", "刷新 SMART 数据(&R)", "SMART データを再読み込み(&R)",
                 "SMART 데이터 새로 고침(&R)", "SMART-Daten &aktualisieren",
                 "Actualiser les données SMART(&R)", "Actualizar datos SMART(&R)",
                 "Обновить данные SMART(&R)", "Atualizar dados SMART(&R)",
                 "重新整理 SMART 資料(&R)"),                                        // ActRefresh
        CDI_I18N("&Settings / Preferences...", "设置 / 首选项(&S)...",
                 "設定 / 環境設定(&S)...", "설정 / 기본 설정(&S)...",
                 "&Einstellungen / Voreinstellungen...", "&Paramètres / Préférences...",
                 "&Ajustes / Preferencias...", "&Настройки / Параметры...",
                 "&Configurações / Preferências...", "設定 / 偏好設定(&S)..."),      // ActSettings
        CDI_I18N("E&xit", "退出(&X)", "終了(&X)", "종료(&X)", "B&eenden", "&Quitter",
                 "&Salir", "&Выход", "&Sair", "結束(&X)"),                           // ActExit
        CDI_I18N("&View disk details...", "查看磁盘详情(&D)...", "ディスクの詳細(&D)...",
                 "디스크 상세 정보(&D)...", "Datenträger&details anzeigen...",
                 "Afficher les détails du disque(&D)...", "Ver detalles del disco(&D)...",
                 "Подробности диска(&D)...", "Ver detalhes do disco(&D)...",
                 "檢視磁碟詳情(&D)..."),                                             // ActDetails
        CDI_I18N("&Previous disk", "上一块磁盘(&P)", "前のディスク(&P)", "이전 디스크(&P)",
                 "&Vorheriger Datenträger", "Disque &précédent", "Disco &anterior",
                 "&Предыдущий диск", "Disco &anterior", "上一顆磁碟(&P)"),           // ActPrevDisk
        CDI_I18N("&Next disk", "下一块磁盘(&N)", "次のディスク(&N)", "다음 디스크(&N)",
                 "&Nächster Datenträger", "Disque &suivant", "Disco &siguiente",
                 "&Следующий диск", "Próximo disco", "下一顆磁碟(&N)"),              // ActNextDisk
        CDI_I18N("Permission &troubleshooting...", "权限故障排查(&T)...",
                 "権限トラブルシューティング(&T)...", "권한 문제 해결(&T)...",
                 "Berechtigungs&probleme beheben...", "Dépannage des autorisations(&T)...",
                 "Solucionar problemas de permisos(&T)...", "Устранение проблем с правами(&T)...",
                 "Solucionar problemas de permissão(&T)...", "權限疑難排解(&T)..."),  // ActPermissionHelp
        CDI_I18N("Run as &root (pkexec)", "以 root 运行(&R) (pkexec)",
                 "root として実行(&R) (pkexec)", "root 로 실행(&R) (pkexec)",
                 "Als &root ausführen (pkexec)", "Exécuter en tant que &root (pkexec)",
                 "Ejecutar como &root (pkexec)", "Запустить от &root (pkexec)",
                 "Executar como &root (pkexec)", "以 root 執行(&R) (pkexec)"),       // ActRunAsRoot
        CDI_I18N("&About CrystalDiskInfo Linux", "关于 CrystalDiskInfo Linux(&A)",
                 "CrystalDiskInfo Linux について(&A)", "CrystalDiskInfo Linux 정보(&A)",
                 "Über CrystalDiskInfo Linux(&A)", "À propos de CrystalDiskInfo Linux(&A)",
                 "Acerca de CrystalDiskInfo Linux(&A)", "О CrystalDiskInfo Linux(&A)",
                 "Sobre o CrystalDiskInfo Linux(&A)", "關於 CrystalDiskInfo Linux(&A)"), // ActAbout
        CDI_I18N("&GitHub repository", "GitHub 仓库(&G)", "GitHub リポジトリ(&G)",
                 "GitHub 저장소(&G)", "&GitHub-Repository", "Dépôt &GitHub",
                 "Repositorio &GitHub", "Репозиторий &GitHub", "Repositório &GitHub",
                 "GitHub 儲存庫(&G)"),                                                // ActGitHub
        CDI_I18N("&Project documentation (INSTALL)", "项目说明 / 使用说明(&D)",
                 "プロジェクト文档 (INSTALL)(&D)", "프로젝트 문서 (INSTALL)(&D)",
                 "Projekt&dokumentation (INSTALL)", "Documentation du projet (INSTALL)(&D)",
                 "Documentación del proyecto (INSTALL)(&D)",
                 "Документация проекта (INSTALL)(&D)", "Documentação do projeto (INSTALL)(&D)",
                 "專案說明 / 使用說明(&D)"),                                          // ActProjectDocs
        CDI_I18N("Re-read SMART data from all disks and refresh the view.",
                 "重新读取所有磁盘的 SMART 数据并刷新界面。",
                 "すべてのディスクの SMART データを再読み込みして表示を更新します。",
                 "모든 디스크의 SMART 데이터를 다시 읽고 화면을 새로 고칩니다.",
                 "SMART-Daten aller Datenträger erneut lesen und die Ansicht aktualisieren.",
                 "Relire les données SMART de tous les disques et actualiser l'affichage.",
                 "Volver a leer los datos SMART de todos los discos y actualizar la vista.",
                 "Повторно прочитать данные SMART всех дисков и обновить отображение.",
                 "Reler os dados SMART de todos os discos e atualizar a exibição.",
                 "重新讀取所有磁碟的 SMART 資料並重新整理介面。"),                   // TipRefresh
        CDI_I18N("Change refresh interval, theme and interface language.",
                 "调整刷新间隔、主题和界面语言。",
                 "更新間隔、テーマ、インターフェース言語を変更します。",
                 "새로 고침 간격, 테마 및 인터페이스 언어를 변경합니다.",
                 "Aktualisierungsintervall, Design und Sprache der Oberfläche ändern.",
                 "Modifier l'intervalle d'actualisation, le thème et la langue de l'interface.",
                 "Cambiar el intervalo de actualización, el tema y el idioma de la interfaz.",
                 "Изменить интервал обновления, тему и язык интерфейса.",
                 "Alterar o intervalo de atualização, o tema e o idioma da interface.",
                 "調整重新整理間隔、主題與介面語言。"),                                // TipSettings
        CDI_I18N("Show all SMART attributes and fields for the selected disk.",
                 "显示当前磁盘的全部 SMART 属性和字段。",
                 "選択中のディスクのすべての SMART 属性と項目を表示します。",
                 "선택한 디스크의 모든 SMART 특성과 필드를 표시합니다.",
                 "Alle SMART-Attribute und Felder des ausgewählten Datenträgers anzeigen.",
                 "Afficher tous les attributs et champs SMART du disque sélectionné.",
                 "Mostrar todos los atributos y campos SMART del disco seleccionado.",
                 "Показать все атрибуты и поля SMART выбранного диска.",
                 "Mostrar todos os atributos e campos SMART do disco selecionado.",
                 "顯示目前磁碟的全部 SMART 屬性與欄位。"),                            // TipDetails
        CDI_I18N("Select the previous disk in the device list.",
                 "选择设备列表中的上一块磁盘。",
                 "デバイス一覧の前のディスクを選択します。",
                 "장치 목록에서 이전 디스크를 선택합니다.",
                 "Vorherigen Datenträger in der Geräteliste auswählen.",
                 "Sélectionner le disque précédent dans la liste des périphériques.",
                 "Seleccionar el disco anterior en la lista de dispositivos.",
                 "Выбрать предыдущий диск в списке устройств.",
                 "Selecionar o disco anterior na lista de dispositivos.",
                 "選擇裝置清單中的上一顆磁碟。"),                                     // TipPrevDisk
        CDI_I18N("Select the next disk in the device list.",
                 "选择设备列表中的下一块磁盘。",
                 "デバイス一覧の次のディスクを選択します。",
                 "장치 목록에서 다음 디스크를 선택합니다.",
                 "Nächsten Datenträger in der Geräteliste auswählen.",
                 "Sélectionner le disque suivant dans la liste des périphériques.",
                 "Seleccionar el disco siguiente en la lista de dispositivos.",
                 "Выбрать следующий диск в списке устройств.",
                 "Selecionar o próximo disco na lista de dispositivos.",
                 "選擇裝置清單中的下一顆磁碟。"),                                     // TipNextDisk
        CDI_I18N("Show SMART access permissions and troubleshooting steps.",
                 "查看 SMART 访问权限说明和故障排查步骤。",
                 "SMART アクセス権限とトラブルシューティング手順を表示します。",
                 "SMART 접근 권한 및 문제 해결 단계를 표시합니다.",
                 "Berechtigungen für den SMART-Zugriff und Fehlerbehebung anzeigen.",
                 "Afficher les autorisations d'accès SMART et les étapes de dépannage.",
                 "Mostrar los permisos de acceso SMART y los pasos de solución de problemas.",
                 "Показать права доступа к SMART и шаги устранения неполадок.",
                 "Mostrar permissões de acesso SMART e etapas de solução de problemas.",
                 "顯示 SMART 存取權限說明與疑難排解步驟。"),                          // TipPermissionHelp
        CDI_I18N("Restart the GUI as root through pkexec.",
                 "通过 pkexec 以 root 权限重新启动 GUI。",
                 "pkexec で root 権限の GUI を再起動します。",
                 "pkexec를 통해 root 권한으로 GUI를 다시 시작합니다.",
                 "Die GUI über pkexec als root neu starten.",
                 "Redémarrer l'interface en tant que root via pkexec.",
                 "Reiniciar la interfaz como root mediante pkexec.",
                 "Перезапустить GUI от root через pkexec.",
                 "Reiniciar a interface como root via pkexec.",
                 "透過 pkexec 以 root 權限重新啟動 GUI。"),                            // TipRunAsRoot
        CDI_I18N("Open the project repository on GitHub in the default browser.",
                 "在默认浏览器中打开 GitHub 项目仓库。",
                 "既定のブラウザで GitHub のプロジェクト リポジトリを開きます。",
                 "기본 브라우저에서 GitHub 프로젝트 저장소를 엽니다.",
                 "Das Projektrepository auf GitHub im Standardbrowser öffnen.",
                 "Ouvrir le dépôt du projet sur GitHub dans le navigateur par défaut.",
                 "Abrir el repositorio del proyecto en GitHub en el navegador predeterminado.",
                 "Открыть репозиторий проекта на GitHub в браузере по умолчанию.",
                 "Abrir o repositório do projeto no GitHub no navegador padrão.",
                 "在預設瀏覽器中開啟 GitHub 專案儲存庫。"),                            // TipGitHub
        CDI_I18N("Open INSTALL.md with installation and usage instructions.",
                 "打开 INSTALL.md 安装与使用说明。",
                 "インストールと使用方法を記載した INSTALL.md を開きます。",
                 "설치 및 사용 지침이 있는 INSTALL.md를 엽니다.",
                 "INSTALL.md mit Installations- und Nutzungshinweisen öffnen.",
                 "Ouvrir INSTALL.md avec les instructions d'installation et d'utilisation.",
                 "Abrir INSTALL.md con las instrucciones de instalación y uso.",
                 "Открыть INSTALL.md с инструкциями по установке и использованию.",
                 "Abrir INSTALL.md com instruções de instalação e uso.",
                 "開啟含安裝與使用說明的 INSTALL.md。"),                              // TipProjectDocs
        CDI_I18N("Open link", "打开链接", "リンクを開く", "링크 열기", "Link öffnen",
                 "Ouvrir le lien", "Abrir enlace", "Открыть ссылку", "Abrir link",
                 "開啟連結"),                                                        // OpenUrlTitle
        CDI_I18N("Could not open the link. Visit:\n%1", "无法打开链接。请访问：\n%1",
                 "リンクを開けませんでした。次にアクセスしてください：\n%1",
                 "링크를 열 수 없습니다. 다음을 방문하세요:\n%1",
                 "Link konnte nicht geöffnet werden. Bitte besuchen:\n%1",
                 "Impossible d'ouvrir le lien. Veuillez visiter :\n%1",
                 "No se pudo abrir el enlace. Visite:\n%1",
                 "Не удалось открыть ссылку. Перейдите:\n%1",
                 "Não foi possível abrir o link. Acesse:\n%1",
                 "無法開啟連結。請造訪：\n%1"),                                        // OpenUrlFail
        // Language names are always shown in their native form; they must not
        // be translated with the current UI language.
        CDI_I18N("English", "English", "English", "English", "English", "English",
                 "English", "English", "English", "English"),                      // LangEnglish
        CDI_I18N("简体中文", "简体中文", "简体中文", "简体中文", "简体中文", "简体中文",
                 "简体中文", "简体中文", "简体中文", "简体中文"),                    // LangChinese
        CDI_I18N("日本語", "日本語", "日本語", "日本語", "日本語", "日本語",
                 "日本語", "日本語", "日本語", "日本語"),                             // LangJapanese
        CDI_I18N("한국어", "한국어", "한국어", "한국어", "한국어", "한국어",
                 "한국어", "한국어", "한국어", "한국어"),                             // LangKorean
        CDI_I18N("Deutsch", "Deutsch", "Deutsch", "Deutsch", "Deutsch", "Deutsch",
                 "Deutsch", "Deutsch", "Deutsch", "Deutsch"),                      // LangGerman
        CDI_I18N("Français", "Français", "Français", "Français", "Français", "Français",
                 "Français", "Français", "Français", "Français"),                   // LangFrench
        CDI_I18N("Español", "Español", "Español", "Español", "Español", "Español",
                 "Español", "Español", "Español", "Español"),                       // LangSpanish
        CDI_I18N("Русский", "Русский", "Русский", "Русский", "Русский", "Русский",
                 "Русский", "Русский", "Русский", "Русский"),                      // LangRussian
        CDI_I18N("Português", "Português", "Português", "Português", "Português", "Português",
                 "Português", "Português", "Português", "Português"),                // LangPortuguese
        CDI_I18N("繁體中文", "繁體中文", "繁體中文", "繁體中文", "繁體中文", "繁體中文",
                 "繁體中文", "繁體中文", "繁體中文", "繁體中文"),                    // LangChineseTraditional
        CDI_I18N("Ready", "就绪", "準備完了", "준비됨", "Bereit", "Prêt", "Listo",
                 "Готово", "Pronto", "就緒"),                                         // StatusReady
        CDI_I18N("%1 disk(s) found", "找到 %1 块磁盘", "%1 台のディスクが見つかりました",
                 "%1개의 디스크를 찾았습니다", "%1 Datenträger gefunden",
                 "%1 disque(s) trouvé(s)", "Se encontraron %1 disco(s)",
                 "Найдено дисков: %1", "Encontrado(s) %1 disco(s)",
                 "找到 %1 顆磁碟"),                                                   // StatusDisksFound
        CDI_I18N("SMART read failed: %1", "SMART 读取失败：%1",
                 "SMART の読み取りに失敗しました：%1", "SMART 읽기 실패: %1",
                 "SMART-Lesen fehlgeschlagen: %1", "Échec de lecture SMART : %1",
                 "Error al leer SMART: %1", "Ошибка чтения SMART: %1",
                 "Falha ao ler SMART: %1", "SMART 讀取失敗：%1"),                     // StatusReadFailed
        CDI_I18N("Selected: %1", "已选择：%1", "選択中：%1", "선택됨: %1",
                 "Ausgewählt: %1", "Sélectionné : %1", "Seleccionado: %1",
                 "Выбрано: %1", "Selecionado: %1", "已選擇：%1"),                    // StatusSelected
        CDI_I18N("Good", "良好", "正常", "양호", "Gut", "Bon", "Bueno", "Хорошо",
                 "Bom", "良好"),                                                      // HealthGood
        CDI_I18N("Caution", "注意", "注意", "주의", "Achtung", "Attention", "Precaución",
                 "Внимание", "Atenção", "注意"),                                      // HealthCaution
        CDI_I18N("Bad", "损坏", "不良", "불량", "Schlecht", "Mauvais", "Malo", "Плохо",
                 "Ruim", "損壞"),                                                      // HealthBad
        CDI_I18N("Unknown", "未知", "不明", "알 수 없음", "Unbekannt", "Inconnu",
                 "Desconocido", "Неизвестно", "Desconhecido", "未知"),                // HealthUnknown
        CDI_I18N("SATA", "SATA", "SATA", "SATA", "SATA", "SATA", "SATA", "SATA",
                 "SATA", "SATA"),                                                     // BusSata
        CDI_I18N("NVMe", "NVMe", "NVMe", "NVMe", "NVMe", "NVMe", "NVMe", "NVMe",
                 "NVMe", "NVMe"),                                                     // BusNvme
        CDI_I18N("USB", "USB", "USB", "USB", "USB", "USB", "USB", "USB", "USB",
                 "USB"),                                                              // BusUsb
        CDI_I18N("SAS", "SAS", "SAS", "SAS", "SAS", "SAS", "SAS", "SAS", "SAS",
                 "SAS"),                                                              // BusSas
        CDI_I18N("Unknown", "未知", "不明", "알 수 없음", "Unbekannt", "Inconnu",
                 "Desconocido", "Неизвестно", "Desconhecido", "未知"),                // BusUnknown
        CDI_I18N("N/A", "N/A", "N/A", "N/A", "N/A", "N/A", "N/A", "Н/Д", "N/A",
                 "N/A"),                                                              // NA
        CDI_I18N("No disks", "无磁盘", "ディスクがありません", "디스크가 없습니다",
                 "Keine Datenträger", "Aucun disque", "No hay discos", "Нет дисков",
                 "Nenhum disco", "沒有磁碟"),                                          // NoDisks
        CDI_I18N("No disks detected. Try:\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  (then log in again)\n"
                 "  sudo %1\n"
                 "See Help > Permission help for details.",
                 "未检测到磁盘。可尝试：\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  （然后重新登录）\n"
                 "  sudo %1\n"
                 "详见“帮助 > 权限帮助”。",
                 "ディスクが検出されません。以下を試してください：\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  （再ログイン）\n"
                 "  sudo %1\n"
                 "詳細は「ヘルプ > 権限トラブルシューティング」を参照してください。",
                 "디스크가 감지되지 않았습니다. 다음을 시도하세요:\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  (다시 로그인)\n"
                 "  sudo %1\n"
                 "자세한 내용은 도움말 > 권한 문제 해결을 참조하세요.",
                 "Keine Datenträger erkannt. Versuchen Sie:\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  (danach erneut anmelden)\n"
                 "  sudo %1\n"
                 "Siehe Hilfe > Berechtigungsprobleme beheben.",
                 "Aucun disque détecté. Essayez :\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  (puis reconnectez-vous)\n"
                 "  sudo %1\n"
                 "Voir Aide > Dépannage des autorisations.",
                 "No se detectaron discos. Pruebe:\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  (luego inicie sesión de nuevo)\n"
                 "  sudo %1\n"
                 "Consulte Ayuda > Solucionar problemas de permisos.",
                 "Диски не обнаружены. Попробуйте:\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  (затем войдите снова)\n"
                 "  sudo %1\n"
                 "См. Справка > Устранение проблем с правами.",
                 "Nenhum disco detectado. Tente:\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  (depois entre novamente)\n"
                 "  sudo %1\n"
                 "Consulte Ajuda > Solucionar problemas de permissão.",
                 "沒有偵測到磁碟。可嘗試：\n"
                 "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
                 "  sudo usermod -aG disk $USER  （然後重新登入）\n"
                 "  sudo %1\n"
                 "詳見「說明 > 權限疑難排解」。"),                                     // NoDisksHint
        CDI_I18N("Firmware", "固件版本", "ファームウェア", "펌웨어", "Firmware",
                 "Micrologiciel", "Firmware", "Прошивка", "Firmware", "韌體版本"),    // LabelFirmware
        CDI_I18N("Serial Number", "序列号", "シリアル番号", "시리얼 번호",
                 "Seriennummer", "Numéro de série", "Número de serie",
                 "Серийный номер", "Número de série", "序號"),                        // LabelSerial
        CDI_I18N("Interface / Bus", "接口 / 总线", "インターフェース / バス",
                 "인터페이스 / 버스", "Schnittstelle / Bus", "Interface / Bus",
                 "Interfaz / Bus", "Интерфейс / шина", "Interface / Barramento",
                 "介面 / 匯流排"),                                                    // LabelInterface
        CDI_I18N("Transfer Mode", "传输模式", "転送モード", "전송 모드",
                 "Übertragungsmodus", "Mode de transfert", "Modo de transferencia",
                 "Режим передачи", "Modo de transferência", "傳輸模式"),              // LabelTransferMode
        CDI_I18N("Device Path", "设备路径", "デバイス パス", "장치 경로",
                 "Gerätepfad", "Chemin du périphérique", "Ruta del dispositivo",
                 "Путь устройства", "Caminho do dispositivo", "裝置路徑"),            // LabelPath
        CDI_I18N("Health Status", "健康状态", "健康状態", "상태", "Zustand",
                 "État de santé", "Estado de salud", "Состояние", "Estado de saúde",
                 "健康狀態"),                                                         // LabelHealthStatus
        CDI_I18N("Temperature", "温度", "温度", "온도", "Temperatur", "Température",
                 "Temperatura", "Температура", "Temperatura", "溫度"),                 // LabelTemperature
        CDI_I18N("Capacity", "容量", "容量", "용량", "Kapazität", "Capacité",
                 "Capacidad", "Ёмкость", "Capacidade", "容量"),                       // Capacity
        CDI_I18N("Life", "寿命", "寿命", "수명", "Lebensdauer", "Durée de vie",
                 "Vida útil", "Ресурс", "Vida útil", "壽命"),                         // Life
        CDI_I18N("%1%", "%1%", "%1%", "%1%", "%1%", "%1%", "%1%", "%1%", "%1%",
                 "%1%"),                                                              // LifePercent
        CDI_I18N("Total Host Reads", "主机总读取", "ホスト総読み込み量",
                 "총 호스트 읽기", "Gesamte Host-Lesezugriffe",
                 "Total des lectures hôte", "Lecturas totales del host",
                 "Всего чтений узлом", "Total de leituras do host",
                 "主機總讀取"),                                                       // TotalHostReads
        CDI_I18N("Total Host Writes", "主机总写入", "ホスト総書き込み量",
                 "총 호스트 쓰기", "Gesamte Host-Schreibzugriffe",
                 "Total des écritures hôte", "Escrituras totales del host",
                 "Всего записей узлом", "Total de gravações do host",
                 "主機總寫入"),                                                       // TotalHostWrites
        CDI_I18N("Rotation Rate", "转速", "回転数", "회전 속도", "Drehzahl",
                 "Vitesse de rotation", "Velocidad de rotación", "Частота вращения",
                 "Taxa de rotação", "轉速"),                                           // RotationRate
        CDI_I18N("----- (SSD)", "----- (SSD)", "----- (SSD)", "----- (SSD)",
                 "----- (SSD)", "----- (SSD)", "----- (SSD)", "----- (SSD)",
                 "----- (SSD)", "----- (SSD)"),                                       // SsdText
        CDI_I18N("Power On Count", "通电次数", "電源投入回数", "전원 켜진 횟수",
                 "Einschaltvorgänge", "Nombre de mises sous tension",
                 "Número de encendidos", "Число включений", "Contagem de ligações",
                 "通電次數"),                                                          // PowerOnCount
        CDI_I18N("Power On Hours", "通电时间", "電源投入時間", "전원 켜진 시간",
                 "Betriebsstunden", "Heures de fonctionnement", "Horas de encendido",
                 "Часы работы", "Horas de uso", "通電時間"),                           // PowerOnHours
        CDI_I18N("Drive Letter", "驱动器号", "ドライブ文字", "드라이브 문자",
                 "Laufwerksbuchstabe", "Lettre de lecteur", "Letra de unidad",
                 "Буква диска", "Letra da unidade", "磁碟機代號"),                     // DriveLetter
        CDI_I18N("Standard", "标准", "規格", "표준", "Standard", "Norme", "Estándar",
                 "Стандарт", "Padrão", "標準"),                                        // Standard
        CDI_I18N("Features", "特性", "機能", "기능", "Funktionen", "Fonctionnalités",
                 "Características", "Функции", "Recursos", "特性"),                    // Features
        CDI_I18N("%1 GB", "%1 GB", "%1 GB", "%1 GB", "%1 GB", "%1 GB", "%1 GB",
                 "%1 ГБ", "%1 GB", "%1 GB"),                                           // UnitGB
        CDI_I18N("%1 TB", "%1 TB", "%1 TB", "%1 TB", "%1 TB", "%1 TB", "%1 TB",
                 "%1 ТБ", "%1 TB", "%1 TB"),                                           // UnitTB
        CDI_I18N("%1 bytes", "%1 字节", "%1 バイト", "%1바이트", "%1 Bytes",
                 "%1 octets", "%1 bytes", "%1 байт", "%1 bytes", "%1 位元組"),         // ExactBytes
        CDI_I18N("%1 GB\n%2", "%1 GB\n%2", "%1 GB\n%2", "%1 GB\n%2", "%1 GB\n%2",
                 "%1 GB\n%2", "%1 GB\n%2", "%1 ГБ\n%2", "%1 GB\n%2", "%1 GB\n%2"),     // ByteDetails
        CDI_I18N("%1 RPM", "%1 RPM", "%1 RPM", "%1 RPM", "%1 RPM", "%1 RPM",
                 "%1 RPM", "%1 об/мин", "%1 RPM", "%1 RPM"),                           // RpmText
        CDI_I18N("%1 h", "%1 小时", "%1 時間", "%1시간", "%1 h", "%1 h", "%1 h",
                 "%1 ч", "%1 h", "%1 小時"),                                          // HoursText
        CDI_I18N("%1 hours (%2 days)", "%1 小时 (%2 天)", "%1 時間 (%2 日)",
                 "%1시간 (%2일)", "%1 Stunden (%2 Tage)", "%1 heures (%2 jours)",
                 "%1 horas (%2 días)", "%1 ч (%2 дн.)", "%1 horas (%2 dias)",
                 "%1 小時 (%2 天)"),                                                  // HoursDaysText
        CDI_I18N("%1 °C", "%1 °C", "%1 °C", "%1 °C", "%1 °C", "%1 °C", "%1 °C",
                 "%1 °C", "%1 °C", "%1 °C"),                                           // TemperatureValue
        CDI_I18N("Disk details - %1", "磁盘详情 - %1", "ディスクの詳細 - %1",
                 "디스크 상세 정보 - %1", "Datenträgerdetails - %1",
                 "Détails du disque - %1", "Detalles del disco - %1",
                 "Подробности диска - %1", "Detalhes do disco - %1",
                 "磁碟詳情 - %1"),                                                    // DetailTitle
        CDI_I18N("No SMART attributes available", "没有可用的 SMART 属性",
                 "使用可能な SMART 属性がありません", "사용 가능한 SMART 특성이 없습니다",
                 "Keine SMART-Attribute verfügbar", "Aucun attribut SMART disponible",
                 "No hay atributos SMART disponibles", "Нет доступных атрибутов SMART",
                 "Nenhum atributo SMART disponível", "沒有可用的 SMART 屬性"),         // DetailNoAttributes
        CDI_I18N("ID", "ID", "ID", "ID", "ID", "ID", "ID", "ID", "ID", "ID"),          // TableId
        CDI_I18N("Attribute Name", "属性名称", "属性名", "특성 이름",
                 "Attributname", "Nom de l'attribut", "Nombre del atributo",
                 "Имя атрибута", "Nome do atributo", "屬性名稱"),                      // TableAttributeName
        CDI_I18N("Current", "当前值", "現在値", "현재값", "Aktuell", "Actuel",
                 "Actual", "Текущее", "Atual", "目前值"),                              // TableCurrent
        CDI_I18N("Worst", "最差值", "最悪値", "최악값", "Schlechtester", "Pire",
                 "Peor", "Худшее", "Pior", "最差値"),                                  // TableWorst
        CDI_I18N("Threshold", "阈值", "しきい値", "임계값", "Schwellenwert",
                 "Seuil", "Umbral", "Порог", "Limiar", "閾值"),                        // TableThreshold
        CDI_I18N("Raw Values", "原始值", "生値", "원시 값", "Rohwerte",
                 "Valeurs brutes", "Valores sin procesar", "Сырые значения",
                 "Valores brutos", "原始值"),                                          // TableRawValues
        CDI_I18N("Status", "状态", "状態", "상태", "Status", "État", "Estado",
                 "Состояние", "Estado", "狀態"),                                       // TableStatus
        CDI_I18N("Critical Warning", "严重警告标志", "クリティカル警告",
                 "치명적 경고", "Kritische Warnung", "Avertissement critique",
                 "Advertencia crítica", "Критическое предупреждение",
                 "Aviso crítico", "嚴重警告標誌"),                                     // NvmeCriticalWarning
        CDI_I18N("Composite Temperature", "综合温度", "複合温度", "복합 온도",
                 "Kombinierte Temperatur", "Température composite",
                 "Temperatura compuesta", "Комбинированная температура",
                 "Temperatura composta", "綜合溫度"),                                  // NvmeCompositeTemperature
        CDI_I18N("Available Spare", "可用备用空间", "利用可能な予備領域",
                 "사용 가능한 예비 공간", "Verfügbares Ersatzmedium",
                 "Espace de rechange disponible", "Espacio de repuesto disponible",
                 "Доступный резерв", "Espaço reserva disponível", "可用備用空間"),      // NvmeAvailableSpare
        CDI_I18N("Available Spare Threshold", "可用备用空间阈值",
                 "利用可能な予備領域のしきい値", "사용 가능한 예비 공간 임계값",
                 "Schwellenwert für verfügbare Ersatzmedien",
                 "Seuil d'espace de rechange disponible",
                 "Umbral de espacio de repuesto disponible",
                 "Порог доступного резерва", "Limiar de espaço reserva disponível",
                 "可用備用空間閾值"),                                                   // NvmeAvailableSpareThreshold
        CDI_I18N("Percentage Used", "已用寿命百分比", "使用率", "사용률",
                 "Verwendeter Anteil", "Pourcentage utilisé", "Porcentaje usado",
                 "Использовано", "Percentual usado", "已用壽命百分比"),                // NvmePercentageUsed
        CDI_I18N("Data Units Read", "读取数据单位数", "読み出しデータ単位数",
                 "읽은 데이터 단위 수", "Gelesene Dateneinheiten",
                 "Unités de données lues", "Unidades de datos leídas",
                 "Прочитанные единицы данных", "Unidades de dados lidas",
                 "讀取資料單位數"),                                                    // NvmeDataUnitsRead
        CDI_I18N("Data Units Written", "写入数据单位数", "書き込みデータ単位数",
                 "쓴 데이터 단위 수", "Geschriebene Dateneinheiten",
                 "Unités de données écrites", "Unidades de datos escritas",
                 "Записанные единицы данных", "Unidades de dados gravadas",
                 "寫入資料單位數"),                                                    // NvmeDataUnitsWritten
        CDI_I18N("Host Read Commands", "主机读取命令数", "ホスト読み取りコマンド数",
                 "호스트 읽기 명령 수", "Host-Lesebefehle", "Commandes de lecture hôte",
                 "Comandos de lectura del host", "Команды чтения узла",
                 "Comandos de leitura do host", "主機讀取命令數"),                     // NvmeHostReadCommands
        CDI_I18N("Host Write Commands", "主机写入命令数", "ホスト書き込みコマンド数",
                 "호스트 쓰기 명령 수", "Host-Schreibbefehle", "Commandes d'écriture hôte",
                 "Comandos de escritura del host", "Команды записи узла",
                 "Comandos de gravação do host", "主機寫入命令數"),                    // NvmeHostWriteCommands
        CDI_I18N("Controller Busy Time", "控制器忙碌状态时间",
                 "コントローラービジー時間", "컨트롤러 바쁜 시간",
                 "Controller-Busy-Zeit", "Temps d'occupation du contrôleur",
                 "Tiempo de ocupación del controlador", "Время занятости контроллера",
                 "Tempo de ocupação do controlador", "控制器忙碌狀態時間"),            // NvmeControllerBusyTime
        CDI_I18N("Power Cycles", "启动-关闭循环次数", "電源投入・遮断回数",
                 "전원 켜기-끄기 횟수", "Ein-Aus-Zyklen", "Cycles de mise sous tension",
                 "Ciclos de encendido", "Циклы включения", "Ciclos de ligação",
                 "啟動-關閉循環次數"),                                                 // NvmePowerCycles
        CDI_I18N("Power-On Hours", "通电时间", "電源投入時間", "전원 켜진 시간",
                 "Betriebsstunden", "Heures sous tension", "Horas de encendido",
                 "Часы работы", "Horas de uso", "通電時間"),                           // NvmePowerOnHours
        CDI_I18N("Unsafe Shutdowns", "不安全关机计数", "異常シャットダウン回数",
                 "비정상 종료 횟수", "Unsichere Abschaltungen",
                 "Arrêts non sécurisés", "Apagados no seguros",
                 "Нерегламентированные отключения", "Desligamentos inseguros",
                 "不安全關機計數"),                                                    // NvmeUnsafeShutdowns
        CDI_I18N("Media and Data Integrity Errors", "介质与数据完整性错误计数",
                 "メディアおよびデータ整合性エラー数", "미디어 및 데이터 무결성 오류 수",
                 "Medien- und Datenintegritätsfehler",
                 "Erreurs d'intégrité des médias et des données",
                 "Errores de integridad de medios y datos",
                 "Ошибки целостности носителя и данных",
                 "Erros de integridade de mídia e dados", "介质与资料完整性错误计数"),  // NvmeMediaDataIntegrityErrors
        CDI_I18N("Error Information Log Entries", "错误日志项数",
                 "エラー情報ログ エントリ数", "오류 정보 로그 항목 수",
                 "Einträge im Fehlerinformationsprotokoll",
                 "Entrées du journal d'erreurs", "Entradas del registro de errores",
                 "Записи журнала ошибок", "Entradas no log de erros",
                 "錯誤日誌項數"),                                                      // NvmeErrorLogEntries
        CDI_I18N("Not provided by cdi_core; shown as \"-\".",
                 "cdi_core 未提供该字段，显示为“-”。",
                 "cdi_core で提供されていない項目です。「-」と表示します。",
                 "cdi_core에서 제공하지 않는 필드이며 \"-\"로 표시됩니다.",
                 "Von cdi_core nicht bereitgestellt; wird als \"-\" angezeigt.",
                 "Non fourni par cdi_core ; affiché comme \"-\".",
                 "No proporcionado por cdi_core; se muestra como \"-\".",
                 "Не предоставляется cdi_core; отображается как \"-\".",
                 "Não fornecido por cdi_core; exibido como \"-\".",
                 "cdi_core 未提供此欄位，顯示為“-”。"),                               // UnavailableTooltip
        CDI_I18N("—", "—", "—", "—", "—", "—", "—", "—", "—", "—"),                   // NotApplicableDash
        CDI_I18N("NVMe does not provide ATA normalized/worst/threshold values",
                 "NVMe 不提供 ATA 归一化/最差/阈值字段",
                 "NVMe は ATA の正規化/最悪/しきい値の値を提供しません",
                 "NVMe는 ATA 정규화/최악/임계값을 제공하지 않습니다",
                 "NVMe liefert keine ATA-normalisierten/-schlechtesten/-Schwellenwerte",
                 "NVMe ne fournit pas de valeurs ATA normalisées/pires/seuils",
                 "NVMe no proporciona valores ATA normalizados/peores/umbral",
                 "NVMe не предоставляет нормализованные/худшие/пороговые значения ATA",
                 "NVMe não fornece valores ATA normalizados/piores/limite",
                 "NVMe 不提供 ATA 正規化/最差/閾值欄位"),                               // NvmeAtaFieldsTooltip
        CDI_I18N("Settings", "设置", "設定", "설정", "Einstellungen", "Paramètres",
                 "Ajustes", "Настройки", "Configurações", "設定"),                     // SettingsTitle
        CDI_I18N("Refresh interval:", "刷新间隔：", "更新間隔：", "새로 고침 간격:",
                 "Aktualisierungsintervall:", "Intervalle d'actualisation :",
                 "Intervalo de actualización:", "Интервал обновления:",
                 "Intervalo de atualização:", "重新整理間隔："),                       // LabelRefreshInterval
        CDI_I18N("Theme:", "主题：", "テーマ：", "테마:", "Design:", "Thème :",
                 "Tema:", "Тема:", "Tema:", "主題："),                                 // LabelTheme
        CDI_I18N("Language:", "语言：", "言語：", "언어:", "Sprache:", "Langue :",
                 "Idioma:", "Язык:", "Idioma:", "語言："),                             // LabelLanguage
        CDI_I18N("Language changes apply immediately to every open window.",
                 "切换语言后会立即更新所有已打开的窗口。",
                 "言語を切り替えると、開いているすべてのウィンドウが即時更新されます。",
                 "언어를 변경하면 열려 있는 모든 창이 즉시 업데이트됩니다.",
                 "Sprachwechsel wird sofort auf alle geöffneten Fenster angewendet.",
                 "Le changement de langue s'applique immédiatement à toutes les fenêtres ouvertes.",
                 "El cambio de idioma se aplica de inmediato a todas las ventanas abiertas.",
                 "Смена языка немедленно применяется ко всем открытым окнам.",
                 "A alteração de idioma é aplicada imediatamente a todas as janelas abertas.",
                 "切換語言後會立即更新所有已開啟的視窗。"),                            // SettingsNote
        CDI_I18N("Fusion", "Fusion", "Fusion", "Fusion", "Fusion", "Fusion", "Fusion",
                 "Fusion", "Fusion", "Fusion"),                                        // StyleFusion
        CDI_I18N("System", "系统", "システム", "시스템", "System", "Système", "Sistema",
                 "Система", "Sistema", "系統"),                                        // StyleSystem
        CDI_I18N("OK", "确定", "OK", "확인", "OK", "OK", "Aceptar", "ОК", "OK",
                 "確定"),                                                              // BtnOk
        CDI_I18N("Cancel", "取消", "キャンセル", "취소", "Abbrechen", "Annuler",
                 "Cancelar", "Отмена", "Cancelar", "取消"),                            // BtnCancel
        CDI_I18N("About CrystalDiskInfo Linux", "关于 CrystalDiskInfo Linux",
                 "CrystalDiskInfo Linux について", "CrystalDiskInfo Linux 정보",
                 "Über CrystalDiskInfo Linux", "À propos de CrystalDiskInfo Linux",
                 "Acerca de CrystalDiskInfo Linux", "О CrystalDiskInfo Linux",
                 "Sobre o CrystalDiskInfo Linux", "關於 CrystalDiskInfo Linux"),       // AboutTitle
        CDI_I18N("CrystalDiskInfo Linux %1\n\n"
                 "Qt Widgets front-end backed by cdi_core.\n"
                 "Features: device list, SMART attributes, health/temperature, per-disk details,\n"
                 "refresh interval and multi-language UI.\n"
                 "Forked from hiyohiyo/CrystalDiskInfo.\n"
                 "License: MIT.\n"
                 "Repository: %2\n"
                 "Language: %3\n"
                 "Refresh interval: %4 s",
                 "CrystalDiskInfo Linux %1\n\n"
                 "基于 cdi_core 的 Qt Widgets 前端。\n"
                 "功能：磁盘列表、SMART 属性、健康状态/温度、磁盘详情、刷新间隔和多语言界面。\n"
                 "派生自 hiyohiyo/CrystalDiskInfo。\n"
                 "许可证：MIT。\n"
                 "仓库地址：%2\n"
                 "语言：%3\n"
                 "刷新间隔：%4 秒",
                 "CrystalDiskInfo Linux %1\n\n"
                 "cdi_core をバックエンドとする Qt Widgets フロントエンド。\n"
                 "機能：ディスク一覧、SMART 属性、健康状態/温度、ディスク詳細、更新間隔、多言語 UI。\n"
                 "hiyohiyo/CrystalDiskInfo からフォーク。\n"
                 "ライセンス：MIT。\n"
                 "リポジトリ：%2\n"
                 "言語：%3\n"
                 "更新間隔：%4 秒",
                 "CrystalDiskInfo Linux %1\n\n"
                 "cdi_core를 사용하는 Qt Widgets 프런트엔드.\n"
                 "기능: 디스크 목록, SMART 특성, 상태/온도, 디스크 상세, 새로 고침 간격, 다국어 UI.\n"
                 "hiyohiyo/CrystalDiskInfo에서 포크됨.\n"
                 "라이선스: MIT.\n"
                 "저장소: %2\n"
                 "언어: %3\n"
                 "새로 고침 간격: %4초",
                 "CrystalDiskInfo Linux %1\n\n"
                 "Qt-Widgets-Oberfläche mit cdi_core als Backend.\n"
                 "Funktionen: Datenträgerliste, SMART-Attribute, Zustand/Temperatur, Details,\n"
                 "Aktualisierungsintervall und mehrsprachige Oberfläche.\n"
                 "Fork von hiyohiyo/CrystalDiskInfo.\n"
                 "Lizenz: MIT.\n"
                 "Repository: %2\n"
                 "Sprache: %3\n"
                 "Aktualisierungsintervall: %4 s",
                 "CrystalDiskInfo Linux %1\n\n"
                 "Interface Qt Widgets adossée à cdi_core.\n"
                 "Fonctions : liste des disques, attributs SMART, état/température, détails,\n"
                 "intervalle d'actualisation et interface multilingue.\n"
                 "Fork de hiyohiyo/CrystalDiskInfo.\n"
                 "Licence : MIT.\n"
                 "Dépôt : %2\n"
                 "Langue : %3\n"
                 "Intervalle d'actualisation : %4 s",
                 "CrystalDiskInfo Linux %1\n\n"
                 "Interfaz Qt Widgets basada en cdi_core.\n"
                 "Funciones: lista de discos, atributos SMART, estado/temperatura, detalles,\n"
                 "intervalo de actualización e interfaz multilingüe.\n"
                 "Bifurcado de hiyohiyo/CrystalDiskInfo.\n"
                 "Licencia: MIT.\n"
                 "Repositorio: %2\n"
                 "Idioma: %3\n"
                 "Intervalo de actualización: %4 s",
                 "CrystalDiskInfo Linux %1\n\n"
                 "Интерфейс Qt Widgets на базе cdi_core.\n"
                 "Функции: список дисков, атрибуты SMART, состояние/температура, детали,\n"
                 "интервал обновления и многоязычный интерфейс.\n"
                 "Форк hiyohiyo/CrystalDiskInfo.\n"
                 "Лицензия: MIT.\n"
                 "Репозиторий: %2\n"
                 "Язык: %3\n"
                 "Интервал обновления: %4 с",
                 "CrystalDiskInfo Linux %1\n\n"
                 "Interface Qt Widgets com cdi_core.\n"
                 "Recursos: lista de discos, atributos SMART, saúde/temperatura, detalhes,\n"
                 "intervalo de atualização e interface multilíngue.\n"
                 "Fork de hiyohiyo/CrystalDiskInfo.\n"
                 "Licença: MIT.\n"
                 "Repositório: %2\n"
                 "Idioma: %3\n"
                 "Intervalo de atualização: %4 s",
                 "CrystalDiskInfo Linux %1\n\n"
                 "基於 cdi_core 的 Qt Widgets 前端。\n"
                 "功能：磁碟列表、SMART 屬性、健康狀態/溫度、磁碟詳情、重新整理間隔與多語言介面。\n"
                 "派生自 hiyohiyo/CrystalDiskInfo。\n"
                 "授權：MIT。\n"
                 "儲存庫：%2\n"
                 "語言：%3\n"
                 "重新整理間隔：%4 秒"),                                                // AboutText
        CDI_I18N("Permission help", "权限帮助", "権限ヘルプ", "권한 도움말",
                 "Berechtigungshilfe", "Aide sur les autorisations",
                 "Ayuda de permisos", "Справка по правам", "Ajuda de permissão",
                 "權限說明"),                                                          // PermissionTitle
        CDI_I18N("SMART needs raw device access. Choose one of these fixes:\n\n"
                 "1) Reinstall the .deb (v0.1.5+): postinst sets\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search on the binaries.\n\n"
                 "2) One-off fix for an installed binary:\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) Add your account to the disk group and log in again:\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) Or just run it as root:\n"
                 "   sudo crystaldiskinfo\n\n"
                 "Help > Run as root (pkexec) can do option 4 for you.",
                 "读取 SMART 需要原始设备访问权限。可选以下任一方式：\n\n"
                 "1) 重新安装 .deb（v0.1.5+）：postinst 会为程序设置\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search 能力。\n\n"
                 "2) 对已安装的程序一次性赋权：\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) 将当前账户加入 disk 组并重新登录：\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) 或直接用 root 运行：\n"
                 "   sudo crystaldiskinfo\n\n"
                 "也可通过“帮助 > 以 root 运行 (pkexec)”执行方式 4。",
                 "SMART には生デバイスへのアクセス権限が必要です。次のいずれかを選択してください：\n\n"
                 "1) .deb（v0.1.5 以降）を再インストールします。postinst がバイナリに\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search を設定します。\n\n"
                 "2) インストール済みバイナリに一度だけ権限を付与：\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) アカウントを disk グループに追加して再ログイン：\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) root で実行：\n"
                 "   sudo crystaldiskinfo\n\n"
                 "「ヘルプ > root として実行 (pkexec)」で方法 4 を実行できます。",
                 "SMART에는 원시 장치 접근 권한이 필요합니다. 다음 중 하나를 선택하세요:\n\n"
                 "1) .deb(v0.1.5 이상)를 다시 설치하면 postinst가 바이너리에\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search를 설정합니다.\n\n"
                 "2) 설치된 바이너리에 일회성 권한 부여:\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) 계정을 disk 그룹에 추가하고 다시 로그인:\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) root로 실행:\n"
                 "   sudo crystaldiskinfo\n\n"
                 "도움말 > root로 실행(pkexec)에서 4번을 수행할 수 있습니다.",
                 "SMART benötigt direkten Gerätezugriff. Wählen Sie eine der folgenden Lösungen:\n\n"
                 "1) Installieren Sie das .deb-Paket (v0.1.5+) erneut; postinst setzt\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search auf die Binaries.\n\n"
                 "2) Einmalige Rechtevergabe für eine installierte Binary:\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) Konto zur disk-Gruppe hinzufügen und erneut anmelden:\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) Einfach als root ausführen:\n"
                 "   sudo crystaldiskinfo\n\n"
                 "Hilfe > Als root ausführen (pkexec) übernimmt Option 4.",
                 "SMART nécessite un accès brut au périphérique. Choisissez l'une des solutions :\n\n"
                 "1) Réinstaller le paquet .deb (v0.1.5+) : postinst définit\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search sur les binaires.\n\n"
                 "2) Attribution unique des droits pour un binaire installé :\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) Ajouter votre compte au groupe disk, puis vous reconnecter :\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) Ou lancer en root :\n"
                 "   sudo crystaldiskinfo\n\n"
                 "Aide > Exécuter en tant que root (pkexec) peut effectuer l'option 4.",
                 "SMART necesita acceso directo al dispositivo. Elija una de estas soluciones:\n\n"
                 "1) Reinstalar el paquete .deb (v0.1.5+): postinst establece\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search en los binarios.\n\n"
                 "2) Dar permisos una sola vez a un binario instalado:\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) Añadir su cuenta al grupo disk e iniciar sesión de nuevo:\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) O ejecutarlo como root:\n"
                 "   sudo crystaldiskinfo\n\n"
                 "Ayuda > Ejecutar como root (pkexec) realiza la opción 4.",
                 "SMART требует прямого доступа к устройству. Выберите один из способов:\n\n"
                 "1) Переустановите пакет .deb (v0.1.5+): postinst установит\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search для бинарников.\n\n"
                 "2) Однократная выдача прав установленному бинарнику:\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) Добавьте учётную запись в группу disk и войдите снова:\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) Или запустите от root:\n"
                 "   sudo crystaldiskinfo\n\n"
                 "Справка > Запустить от root (pkexec) выполняет вариант 4.",
                 "O SMART requer acesso direto ao dispositivo. Escolha uma destas soluções:\n\n"
                 "1) Reinstale o .deb (v0.1.5+): o postinst define\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search nos binários.\n\n"
                 "2) Conceder permissão única a um binário instalado:\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) Adicione sua conta ao grupo disk e entre novamente:\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) Ou execute como root:\n"
                 "   sudo crystaldiskinfo\n\n"
                 "Ajuda > Executar como root (pkexec) faz a opção 4.",
                 "讀取 SMART 需要原始裝置存取權限。可選擇以下任一方式：\n\n"
                 "1) 重新安裝 .deb（v0.1.5+）：postinst 會為程式設定\n"
                 "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search 能力。\n\n"
                 "2) 對已安裝的程式一次性賦權：\n"
                 "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
                 "3) 將目前帳戶加入 disk 群組並重新登入：\n"
                 "   sudo usermod -aG disk $USER\n\n"
                 "4) 或直接用 root 執行：\n"
                 "   sudo crystaldiskinfo\n\n"
                 "也可透過「說明 > 以 root 執行 (pkexec)」執行方式 4。"),                 // PermissionText
        CDI_I18N("Run as root", "以 root 运行", "root として実行", "root로 실행",
                 "Als root ausführen", "Exécuter en tant que root", "Ejecutar como root",
                 "Запустить от root", "Executar como root", "以 root 執行"),          // RootTitle
        CDI_I18N("Could not start pkexec. Use:\n  sudo %1",
                 "无法启动 pkexec。请手动执行：\n  sudo %1",
                 "pkexec を起動できません。次を実行してください：\n  sudo %1",
                 "pkexec를 시작할 수 없습니다. 다음을 사용하세요:\n  sudo %1",
                 "pkexec konnte nicht gestartet werden. Verwenden Sie:\n  sudo %1",
                 "Impossible de démarrer pkexec. Utilisez :\n  sudo %1",
                 "No se pudo iniciar pkexec. Use:\n  sudo %1",
                 "Не удалось запустить pkexec. Используйте:\n  sudo %1",
                 "Não foi possível iniciar o pkexec. Use:\n  sudo %1",
                 "無法啟動 pkexec。請手動執行：\n  sudo %1"),                           // RootFail
    };
    static_assert(sizeof(kEntries) / sizeof(kEntries[0]) ==
                      static_cast<std::size_t>(Key::KeyCount),
                  "i18n table must cover every Key");
    return kEntries[static_cast<std::size_t>(key)];
}

#undef CDI_I18N

struct LanguageInfo {
    Language language;
    const char* code;
    Key labelKey;
};

inline const std::array<LanguageInfo, kLanguageCount>& languageInfos()
{
    static constexpr std::array<LanguageInfo, kLanguageCount> kInfos{{
        { Language::English, "en", Key::LangEnglish },
        { Language::Chinese, "zh", Key::LangChinese },
        { Language::Japanese, "ja", Key::LangJapanese },
        { Language::Korean, "ko", Key::LangKorean },
        { Language::German, "de", Key::LangGerman },
        { Language::French, "fr", Key::LangFrench },
        { Language::Spanish, "es", Key::LangSpanish },
        { Language::Russian, "ru", Key::LangRussian },
        { Language::Portuguese, "pt", Key::LangPortuguese },
        { Language::ChineseTraditional, "zh-TW", Key::LangChineseTraditional },
    }};
    return kInfos;
}

inline Language languageFromCode(const QString& code)
{
    const QString normalized = code.trimmed().toLower();
    if (normalized == QStringLiteral("zh-tw") || normalized == QStringLiteral("zh_tw") ||
        normalized == QStringLiteral("zh-hant") || normalized == QStringLiteral("zh_hant") ||
        normalized == QStringLiteral("zhtw"))
        return Language::ChineseTraditional;
    if (normalized.startsWith(QStringLiteral("ja")))
        return Language::Japanese;
    if (normalized.startsWith(QStringLiteral("ko")))
        return Language::Korean;
    if (normalized.startsWith(QStringLiteral("de")))
        return Language::German;
    if (normalized.startsWith(QStringLiteral("fr")))
        return Language::French;
    if (normalized.startsWith(QStringLiteral("es")))
        return Language::Spanish;
    if (normalized.startsWith(QStringLiteral("ru")))
        return Language::Russian;
    if (normalized.startsWith(QStringLiteral("pt")))
        return Language::Portuguese;
    if (normalized.startsWith(QStringLiteral("zh")))
        return Language::Chinese;
    return Language::English;
}

inline QString languageCode(Language lang)
{
    for (const LanguageInfo& info : languageInfos()) {
        if (info.language == lang)
            return QString::fromLatin1(info.code);
    }
    return QStringLiteral("en");
}

inline Key languageLabelKey(Language lang)
{
    for (const LanguageInfo& info : languageInfos()) {
        if (info.language == lang)
            return info.labelKey;
    }
    return Key::LangEnglish;
}

inline Language readLanguageFromSettings()
{
    QSettings settings(cdi_gui::settingsFilePath(), QSettings::IniFormat);
    return languageFromCode(settings.value(QStringLiteral("language"),
                                           QStringLiteral("en")).toString());
}

inline Language& languageRef()
{
    static Language current = readLanguageFromSettings();
    return current;
}

inline void loadFromSettings()
{
    (void)languageRef();
}

inline Language language()
{
    return languageRef();
}

inline QString languageCode()
{
    return languageCode(language());
}

inline void setLanguageCode(const QString& code, bool persist = true)
{
    languageRef() = languageFromCode(code);
    if (persist) {
        cdi_gui::ensureConfigDir();
        QSettings settings(cdi_gui::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("language"), languageCode());
        settings.sync();
    }
}

inline QString tr(Key key)
{
    const Entry& e = entry(key);
    const char* value = e.text[static_cast<std::size_t>(language())];
    if (value == nullptr || *value == '\0')
        value = e.text[static_cast<std::size_t>(Language::English)];
    return QString::fromUtf8(value);
}

inline QString naText()
{
    return tr(Key::NA);
}

inline QString notApplicableDashText()
{
    return tr(Key::NotApplicableDash);
}

inline QString nvmeAtaFieldsTooltip()
{
    return tr(Key::NvmeAtaFieldsTooltip);
}

inline QString valueOrNa(const std::string& value)
{
    return value.empty() ? naText() : QString::fromUtf8(value.c_str());
}

inline QString labeledValue(Key labelKey, const QString& value)
{
    return tr(labelKey) + QStringLiteral(": ") + value;
}

inline QString capacityText(std::uint64_t bytes)
{
    if (bytes == 0)
        return naText();
    const double gb = static_cast<double>(bytes) / 1000000000.0;
    return tr(Key::UnitGB).arg(QString::number(gb, 'f', 1));
}

inline QString byteCountText(std::uint64_t bytes)
{
    if (bytes == 0)
        return naText();
    const double gb = static_cast<double>(bytes) / 1000000000.0;
    if (gb >= 1000.0)
        return tr(Key::UnitTB).arg(QString::number(gb / 1000.0, 'f', 2));
    return tr(Key::UnitGB).arg(QString::number(gb, 'f', 1));
}

inline QString exactBytesText(std::uint64_t bytes)
{
    return tr(Key::ExactBytes).arg(QString::number(static_cast<qulonglong>(bytes)));
}

inline QString byteDetailsTooltip(std::uint64_t bytes)
{
    const double gb = static_cast<double>(bytes) / 1000000000.0;
    return tr(Key::ByteDetails).arg(QString::number(gb, 'f', 2), exactBytesText(bytes));
}

inline QString lifeText(int percent)
{
    if (percent < 0 || percent > 100)
        return naText();
    return tr(Key::LifePercent).arg(QString::number(percent));
}

inline QString rotationRateText(int rate)
{
    if (rate == 0)
        return tr(Key::SsdText);
    if (rate < 0)
        return naText();
    return tr(Key::RpmText).arg(QString::number(rate));
}

inline QString countText(std::uint64_t count)
{
    return count == 0 ? naText() : QString::number(static_cast<qulonglong>(count));
}

inline QString hoursText(std::uint64_t hours)
{
    if (hours == 0)
        return naText();
    const QString hourCount = QString::number(static_cast<qulonglong>(hours));
    if (hours > 24) {
        return tr(Key::HoursDaysText)
            .arg(hourCount, QString::number(static_cast<double>(hours) / 24.0, 'f', 1));
    }
    return tr(Key::HoursText).arg(hourCount);
}

inline QString temperatureText(int celsius)
{
    if (celsius <= -273)
        return naText();
    return tr(Key::TemperatureValue).arg(QString::number(celsius));
}

inline QString transferText(const cdi::SmartData& data)
{
    return valueOrNa(data.transfer_mode);
}

inline QString smartIdText(std::uint8_t id)
{
    return QString::number(static_cast<int>(id), 16)
        .toUpper()
        .rightJustified(2, QLatin1Char('0'));
}

inline QString smartRawText(std::uint64_t raw)
{
    return QString::number(static_cast<qulonglong>(raw), 16)
        .toUpper()
        .rightJustified(16, QLatin1Char('0'));
}

inline QString smartCurrentText(const cdi::SmartAttribute& attr, bool nvme)
{
    if (!nvme)
        return attr.normalized < 0 ? naText() : QString::number(attr.normalized);

    const QString dash = notApplicableDashText();
    switch (attr.id) {
    case 0x01:
        if (attr.normalized >= 0)
            return QString::number(attr.normalized);
        return attr.raw == 0 ? QStringLiteral("100") : QStringLiteral("0");
    case 0x02:
        if (attr.raw >= 200 && attr.raw <= 500)
            return tr(Key::TemperatureValue).arg(QString::number(static_cast<int>(attr.raw) - 273));
        return naText();
    case 0x03:
        return attr.normalized < 0 ? naText() : QString::number(attr.normalized);
    case 0x04:
        return QString::number(static_cast<qulonglong>(attr.raw));
    case 0x05:
        return attr.raw <= 100 ? QString::number(static_cast<int>(attr.raw)) : naText();
    case 0x0E:
        return attr.raw == 0 ? QStringLiteral("100") : QStringLiteral("0");
    default:
        return dash;
    }
}

inline QString smartWorstText(const cdi::SmartAttribute& attr, bool nvme)
{
    if (!nvme)
        return QStringLiteral("-");
    return attr.id == 0x01 ? QStringLiteral("100") : notApplicableDashText();
}

inline QString smartThresholdText(const cdi::SmartAttribute& attr, bool nvme,
                                  const std::vector<cdi::SmartAttribute>& attrs)
{
    if (!nvme)
        return QStringLiteral("-");
    if (attr.id == 0x01)
        return QStringLiteral("0");
    if (attr.id == 0x03) {
        for (const cdi::SmartAttribute& other : attrs) {
            if (other.id == 0x04)
                return QString::number(static_cast<qulonglong>(other.raw));
        }
        return naText();
    }
    return notApplicableDashText();
}

inline QString healthName(cdi::Health h)
{
    switch (h) {
    case cdi::Health::Good:    return tr(Key::HealthGood);
    case cdi::Health::Caution: return tr(Key::HealthCaution);
    case cdi::Health::Bad:     return tr(Key::HealthBad);
    case cdi::Health::Unknown:
    default:                   return tr(Key::HealthUnknown);
    }
}

inline QString busName(cdi::Bus b)
{
    switch (b) {
    case cdi::Bus::Sata:    return tr(Key::BusSata);
    case cdi::Bus::Nvme:    return tr(Key::BusNvme);
    case cdi::Bus::Usb:     return tr(Key::BusUsb);
    case cdi::Bus::Sas:     return tr(Key::BusSas);
    case cdi::Bus::Unknown:
    default:                return tr(Key::BusUnknown);
    }
}

inline QString interfaceText(const cdi::SmartData& data)
{
    if (!data.interface_name.empty())
        return valueOrNa(data.interface_name);
    return busName(data.device.bus);
}

inline QString healthLifeText(cdi::Health h, int percent)
{
    return healthName(h) + QStringLiteral(" (") + lifeText(percent) + QStringLiteral(")");
}

inline QString smartAttributeName(const cdi::SmartAttribute& attr, bool nvme)
{
    if (nvme) {
        switch (attr.id) {
        case 0x01: return tr(Key::NvmeCriticalWarning);
        case 0x02: return tr(Key::NvmeCompositeTemperature);
        case 0x03: return tr(Key::NvmeAvailableSpare);
        case 0x04: return tr(Key::NvmeAvailableSpareThreshold);
        case 0x05: return tr(Key::NvmePercentageUsed);
        case 0x06: return tr(Key::NvmeDataUnitsRead);
        case 0x07: return tr(Key::NvmeDataUnitsWritten);
        case 0x08: return tr(Key::NvmeHostReadCommands);
        case 0x09: return tr(Key::NvmeHostWriteCommands);
        case 0x0A: return tr(Key::NvmeControllerBusyTime);
        case 0x0B: return tr(Key::NvmePowerCycles);
        case 0x0C: return tr(Key::NvmePowerOnHours);
        case 0x0D: return tr(Key::NvmeUnsafeShutdowns);
        case 0x0E: return tr(Key::NvmeMediaDataIntegrityErrors);
        case 0x0F: return tr(Key::NvmeErrorLogEntries);
        default: break;
        }
    }
    return valueOrNa(attr.name);
}

// Retranslate every existing window in place.  Widgets that override
// changeEvent() call their own retranslateUi() handler.
inline void notifyLanguageChange()
{
    QEvent event(QEvent::LanguageChange);
    const QWidgetList windows = QApplication::topLevelWidgets();
    for (QWidget* window : windows) {
        if (!window)
            continue;
        QCoreApplication::sendEvent(window, &event);
        const QList<QWidget*> children =
            window->findChildren<QWidget*>(QString(), Qt::FindChildrenRecursively);
        for (QWidget* child : children)
            QCoreApplication::sendEvent(child, &event);
    }
}

} // namespace i18n
} // namespace cdi_gui
