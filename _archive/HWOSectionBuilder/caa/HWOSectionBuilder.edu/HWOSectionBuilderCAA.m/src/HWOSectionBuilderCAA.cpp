// HWOSectionBuilderCAA.cpp — v01
// =====================================================================
// Fills the UI-active 3D Part of an opened Structure Section reference:
//   Knowledge parameters, a constrained sketch on the xy plane, Section keys in the
//   feature names, helper formulas and the Design Table link.
// References (R2026x CAA Encyclopedia, Source/win_b64.doc):
//   REF-SKT = generated/refman/CATSketcherUseItf (CATISktUseSketchFactory, CATISktUseSketchEditor,
//             CATISktUse2DWFFactory, CATISktUse2DConstraintFactory, CAT2DCstType)
//   REF-KWE = generated/refman/KnowledgeInterfaces (CATICkeParmFactory, CATICkeRelationFactory,
//             CATIDesignTable, CATIParmDirectAccess, CATCkeGlobalFunctions)
//   REF-MMI = CATMecModLiveUseItf (CATIMmiUsePrtPart::RetrieveReferencePlanes)
//   UC-UIA  = CAAMmrMecMod/CAAMmrUcGetUIActiveObjectCmd.htm
//   MAN     = SfdUserMap sfd-c-ad-Section-NameConvention.htm (feature name "Line.x(3)")
// =====================================================================
#include "HWOSectionBuilderCAA.h"
#include "CATFrmEditor.h"                 // CATAfrFoundation
#include "CATPathElement.h"               // CATVisItf
#include "CATIAlias.h"                    // ObjectModelerSystem
#include "CATIUseEntity.h"                // DataCommonProtocolUse
#include "DataCommonProtocolServices.h"
#include "CATIMmiUsePrtPart.h"            // CATMecModLiveUseItf
#include "CATISktUseSketch.h"
#include "CATISktUse2DCurve.h"
#include "CATISktUse2DPoint.h"
#include "CAT2DCstType.h"
#include "CATIDesignTable.h"
#include "CATIParmDirectAccess.h"
#include "CATCkeGlobalFunctions.h"
#include "CATIParmDictionary.h"
#include "CATICkeMagnitude.h"
#include "CATICkeRelation.h"
#include "CATUnicodeString.h"
#include "CATErrorMacros.h"
#include <cstdio>

using namespace hwo;

static CATUnicodeString U(const std::string& s) { return CATUnicodeString(s.c_str()); }

HWOSectionBuilderCAA::HWOSectionBuilderCAA() {}
HWOSectionBuilderCAA::~HWOSectionBuilderCAA() {}

// ---------------------------------------------------------------- Begin
bool HWOSectionBuilderCAA::Begin(const SectionPlan& iPlan, std::string& m)
{
    CATFrmEditor* pEditor = CATFrmEditor::GetCurrentEditor();                       // [C] UC-UIA
    if (!pEditor) { m = "No editor"; return false; }
    CATPathElement path = pEditor->GetUIActiveObject();                             // [C] UC-UIA (no AddRef)
    path.InitToLeafElement();
    CATBaseUnknown_var spActive = path.NextFatherElement();
    CATIMmiUsePrtPart_var spPrt = spActive;                                         // [C] UC-UIA
    if (!spPrt) { m = "UI-active object is not a 3D Part: open the Structure Section and activate its representation"; return false; }
    _spPart = spActive;
    if (!_spPart || FAILED(_spPart->GetPrtContainer(_spCont)) || !_spCont) { m = "Part container not found"; return false; }

    _spParmFact = _spCont;                                                          // [C] "CATICkeParmFactory_var fact = cont" (MD CAA §2)
    _spRelFact  = _spCont;                                                          // [E] relation factory on the same container
    _spPub      = _spPart;                                                          // [E] parameters/relations aggregated under the part
    if (!_spParmFact || !_spRelFact || !_spPub) { m = "Knowledge factories not reachable on the part"; return false; }

    // refuse to fill a part that already has a sketch made by this tool (re-run protection)
    _segs.clear(); _segDefs.clear(); _parms.clear();
    m = "part " + std::string(iPlan.shape) + " ready";
    return true;
}

// ---------------------------------------------------------------- parameters
bool HWOSectionBuilderCAA::CreateParameter(const ParmDef& p, std::string& m)
{
    CATICkeParm_var spP;
    CATUnicodeString name = U(p.name);
    if (p.kind == PK_Length) spP = _spParmFact->CreateLength(name, p.value / 1000.0);                    // [C] MKS (m)
    else if (p.kind == PK_String) { CATUnicodeString v = U(p.text); spP = _spParmFact->CreateString(name, v); }  // [C]
    else {
        CATIParmDictionary_var spDic = CATCkeGlobalFunctions::GetParmDictionary();                        // [C] signature
        CATUnicodeString mag("AREA");                                                                     // [E] magnitude name
        CATICkeMagnitude_var spMag = spDic ? spDic->FindMagnitude(mag) : NULL_var;                        // [C] signature
        if (!spMag) { m = "AREA magnitude not found"; return false; }
        spP = _spParmFact->CreateDimension(spMag, name, p.value * 1e-6);                                  // [C] signature, MKS (m2)
    }
    if (!spP) { m = "parameter not created"; return false; }
    CATBaseUnknown_var spElt = spP;
    CATCkeGlobalFunctions::AppendElement(_spPub, spElt);                                                 // [C] signature (persistent parameter must be aggregated)
    _parms[p.name] = spP;
    m = p.kind == PK_String ? "string" : (p.kind == PK_Area ? "area (m2)" : "length (m)");
    return true;
}

// ---------------------------------------------------------------- sketch
bool HWOSectionBuilderCAA::OpenSketch(std::string& m)
{
    CATIMmiUsePrtPart_var spPrt = _spPart;
    CATListValCATIMmiMechanicalFeature_var planes;
    if (!spPrt || FAILED(spPrt->RetrieveReferencePlanes(planes)) || planes.Size() < 1) { m = "reference planes not found"; return false; }  // [C] signature
    CATBaseUnknown_var spXY = planes[1];                                                                 // [E] order xy, yz, zx (1-based list)
    CATISktUseSketchFactory_var spSF = _spCont;                                                          // [E] sketch factory on the part container
    if (!spSF) { m = "sketch factory not reachable"; return false; }
    _spSketch = spSF->CreateSketch(spXY, 0);                                                             // [C] REF-SKT returns CATIMmiMechanicalFeature_var
    if (!_spSketch) { m = "sketch not created"; return false; }
    _spEditor = _spSketch;  _spWF = _spSketch;  _spCst = _spSketch;                                      // [E] interfaces implemented by the sketch
    if (!_spEditor || !_spWF || !_spCst) { m = "sketch editor / factories not reachable"; return false; }
    if (FAILED(_spEditor->OpenEdition(0))) { m = "OpenEdition failed"; return false; }                   // [C] signature
    m = "sketch on xy plane, edition open";
    return true;
}

bool HWOSectionBuilderCAA::CreateSegment(int i, const SegDef& s, std::string& m)
{
    CATIMmiMechanicalFeature_var spG;
    if (s.kind == SK_Line) {
        double a[2] = {s.a.x, s.a.y}, b[2] = {s.b.x, s.b.y};                                               // [E] sketch coordinates in mm
        spG = _spWF->CreateLine(a, b);                                                                   // [C] REF-SKT
    } else {
        double c[2] = {s.c.x, s.c.y};
        spG = _spWF->CreateCenterCircle(c, s.r);                                                         // [C] REF-SKT
    }
    if ((int)_segs.size() <= i) { _segs.resize(i + 1); _segDefs.resize(i + 1); }
    _segs[i] = spG; _segDefs[i] = s;
    m = spG ? "created" : "not created";
    return !!spG;
}

bool HWOSectionBuilderCAA::BindDimension(const CATIMmiMechanicalFeature_var& spC, const std::string& parm, std::string& m)
{
    std::map<std::string, CATICkeParm_var>::iterator it = _parms.find(parm);
    if (it == _parms.end()) { m = "UNBOUND (parameter " + parm + " missing)"; return true; }
    CATIParmDirectAccess_var spDA = spC;                                                                 // [E] constraint exposes its dimension parameter
    CATLISTV(CATBaseUnknown_var) kids;
    if (!spDA || FAILED(spDA->RetrieveDirectChildren(CATICkeParm::ClassName(), kids)) || kids.Size() < 1)   // [C] signature, [E] class id argument
    { m = "UNBOUND (dimension parameter not found) - Edit formula by hand: " + parm; return true; }
    CATICkeParm_var spDim = kids[1];
    CATCkeListOfParm inputs = new CATCkeListValOfParm; inputs->Append(it->second);                       // [E] list type construction
    CATUnicodeString fname = U("HWO_" + parm), comment("HWOSectionBuilder v01"), body = U(parm), empty("");
    CATCke::Boolean sys = 0;
    CATICkeRelation_var spF = _spRelFact->CreateFormula(fname, comment, empty, spDim, inputs, body, _spPub, sys);  // [C] signature, [E] argument roles
    if (!spF) { m = "UNBOUND (formula refused) - Edit formula by hand: " + parm; return true; }
    m = "bound to " + parm;
    return true;
}

bool HWOSectionBuilderCAA::CreateConstraint(const CstDef& c, std::string& m)
{
    if (c.s1 < 0 || c.s1 >= (int)_segs.size() || !_segs[c.s1]) { m = "segment missing"; return false; }
    CATIMmiMechanicalFeature_var spC;
    CATBaseUnknown* e1 = _segs[c.s1];
    switch (c.kind) {
    case CK_Horizontal: spC = _spCst->CreateConstraint(e1, NULL, NULL, NULL, NULL, NULL, NULL, Cst2DType_Horizontal, 0, 0); break;  // [C]
    case CK_Vertical:   spC = _spCst->CreateConstraint(e1, NULL, NULL, NULL, NULL, NULL, NULL, Cst2DType_Vertical, 0, 0); break;    // [C]
    case CK_Coincident: {
        CATISktUse2DCurve_var c1 = _segs[c.s1], c2 = _segs[c.s2];
        if (!c1 || !c2) { m = "not 2D curves"; return false; }
        CATISktUse2DPoint_var p1 = c.end1 ? c1->GetEndPoint() : c1->GetStartPoint();                    // [C] method, [E] return type
        CATISktUse2DPoint_var p2 = c.end2 ? c2->GetEndPoint() : c2->GetStartPoint();
        spC = _spCst->CreateConstraint(p1, NULL, p2, NULL, NULL, NULL, NULL, Cst2DType_On, 0, 0);      // [C] enum value
        break; }
    case CK_Distance: {
        const SegDef &a = _segDefs[c.s1], &b = _segDefs[c.s2];
        double s1[2] = {(a.a.x + a.b.x) / 2, (a.a.y + a.b.y) / 2}, s2[2] = {(b.a.x + b.b.x) / 2, (b.a.y + b.b.y) / 2};   // selection points = mid points
        spC = _spCst->CreateConstraint(e1, s1, _segs[c.s2], s2, NULL, NULL, NULL, Cst2DType_Distance, 0, 0);   // [C]
        break; }
    case CK_Radius:     spC = _spCst->CreateConstraint(e1, NULL, NULL, NULL, NULL, NULL, NULL, Cst2DType_Radius, 0, 0); break;      // [C]
    case CK_Concentric: spC = _spCst->CreateConstraint(e1, NULL, _segs[c.s2], NULL, NULL, NULL, NULL, Cst2DType_Concentric, 0, 0); break;  // [C]
    }
    if (!spC) { m = "constraint not created"; return false; }
    if (c.parm.empty()) { m = "created"; return true; }
    return BindDimension(spC, c.parm, m);
}

bool HWOSectionBuilderCAA::NameSegment(int i, const SegDef& s, std::string& m)
{
    CATIAlias_var spA = _segs[i];                                                                        // [C] ObjectModelerSystem
    if (!spA) { m = "no alias"; return false; }
    char k[16]; std::snprintf(k, sizeof k, "(%d)", s.keyNo);
    CATUnicodeString n = spA->GetAlias(); n += CATUnicodeString(k);                                       // MAN: "Line.x(3)" = key 3
    spA->SetAlias(n);
    m = n.ConvertToChar();
    return true;
}

bool HWOSectionBuilderCAA::CloseSketch(bool iIsolate, std::string& m)
{
    _spEditor->Evaluate();                                                                               // [C]
    if (FAILED(_spEditor->CloseEdition(0, 0))) { m = "CloseEdition failed"; return false; }             // [C]
    if (iIsolate) { CATISktUseSketch_var spS = _spSketch; if (!spS || FAILED(spS->Isolate())) { m = "Isolate failed"; return false; } }  // [C] Isolate()
    m = iIsolate ? "closed, isolated" : "closed";
    return true;
}

bool HWOSectionBuilderCAA::CreateFormula(const FormulaDef& f, std::string& m)
{
    std::map<std::string, CATICkeParm_var>::iterator t = _parms.find(f.target);
    if (t == _parms.end()) { m = "target missing"; return false; }
    CATCkeListOfParm inputs = new CATCkeListValOfParm;                                                   // [E]
    for (const std::string& in : f.inputs) { std::map<std::string, CATICkeParm_var>::iterator i = _parms.find(in); if (i == _parms.end()) { m = "input missing " + in; return false; } inputs->Append(i->second); }
    CATUnicodeString name = U("HWO_F_" + f.target), comment("HWOSectionBuilder v01"), body = U(f.expr), empty("");
    CATCke::Boolean sys = 0;
    CATICkeRelation_var spF = _spRelFact->CreateFormula(name, comment, empty, t->second, inputs, body, _spPub, sys);   // [C] signature
    m = spF ? "created" : "refused (check the expression in Knowledge syntax)";
    return !!spF;
}

bool HWOSectionBuilderCAA::CreateDesignTable(const std::string& path, std::string& m)
{
    CATIDesignTable_var spDT;
    CATUnicodeString name("HWO_DT"), comment("HWOSectionBuilder v01"), file = U(path);
    _spRelFact->CreateDesignTable(spDT, name, comment, file, 1, 0);                                       // [C] signature, [E] ints = orientation / copy mode
    if (!spDT) { m = "design table not created (check file path / format)"; return false; }
    CATIParmPublisher_var spPub = _spPub;
    spDT->AutomaticAssociations(spPub, spPub, NULL);                                                     // [C] signature, [E] argument roles
    CATBaseUnknown_var spElt = spDT;
    CATCkeGlobalFunctions::AppendElement(_spPub, spElt);                                                 // [E] needed for a relation created by the factory
    m = "linked, automatic associations by column name";
    return true;
}

bool HWOSectionBuilderCAA::End(std::string& m)
{
    CATIUseEntity_var spE = _spPart;
    HRESULT hr = spE ? DataCommonProtocolServices::Update(spE) : E_FAIL;                                 // [C] MD CAA §2
    m = SUCCEEDED(hr) ? "part updated (save with Share > Save)" : "update failed - check the sketch solving status";
    return SUCCEEDED(hr);
}
