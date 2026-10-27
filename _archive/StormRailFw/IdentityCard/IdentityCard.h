// StormRailFw IdentityCard
// [API 확인] R2026x 에서 아래 Framework 이름이 유효한지, 추가로 필요한 Framework 가 있는지
//            mkCheckSource / mkmk 결과로 확인한다.
AddPrereqComponent("System",                  Public);
AddPrereqComponent("Mathematics",             Public);
AddPrereqComponent("Dialog",                  Public);
AddPrereqComponent("DialogEngine",            Public);
AddPrereqComponent("ApplicationFrame",        Public);
AddPrereqComponent("VisualizationInterfaces", Public);
AddPrereqComponent("GeometricObjects",        Public);
AddPrereqComponent("NewTopologicalObjects",   Public);
AddPrereqComponent("ObjectModelerBase",       Public);
AddPrereqComponent("MecModUseItf",            Public);   // [API 확인] CATIMmiUseGeometricalElement
AddPrereqComponent("SpaceAnalysisInterfaces", Public);   // [API 확인] CATIMeasurablePoint / Plane
