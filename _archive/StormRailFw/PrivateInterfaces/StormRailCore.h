// CAA 표준 Export 매크로 (StormRailCore 모듈)
#ifdef _WINDOWS_SOURCE
#ifdef __StormRailCore
#define ExportedByStormRailCore __declspec(dllexport)
#else
#define ExportedByStormRailCore __declspec(dllimport)
#endif
#else
#define ExportedByStormRailCore
#endif
