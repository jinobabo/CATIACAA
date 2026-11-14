// HWOSmdCatia.cpp (OUT-224 v01) — see ProtectedInterfaces/HWOSmdCatia.h
#include "HWOSmdCatia.h"
#include "HWOSmdSddNav.h"
// frame / selection
#include "CATFrmEditor.h"
#include "CATCSO.h"
#include "CATPathElement.h"
#include "CATApplicationFrame.h"
#include "CATDlgNotify.h"
// PLM / product  [C] CATPLMComponentInterfaces, PLMModelerBaseInterfaces
#include "CATIPLMNavInstance.h"
#include "CATIPLMNavEntity.h"
#include "CATIMovable.h"
#include "CATMathTransformation.h"
#include "CATMathPoint.h"
#include "CATIAlias.h"
#include "CATIUseEntity.h"
#include "DataCommonProtocolServices.h"
#include "CATError.h"
#include "CATErrorMacros.h"
// piping  [C] CATPipeTubeDesignUseItf
#include "CATIPipPipeInstance.h"
#include "CATIPipRigidPipeReference.h"
#include "CATIPipAttrAccess.h"
// knowledge / mechanical / GSD  [C]
#include "CATICkeParm.h"
#include "CATICkeParmFactory.h"
#include "CATIParmPublisher.h"
#include "CATIVisitor.h"
#include "CATIMmiPrtContainer.h"
#include "CATIMmiUseSetFactory.h"
#include "CATIMmiUseBodyContent.h"
#include "CATIPartRequest.h"
#include "CATIGSMUseFactory.h"
#include "CATIGSMUsePointCoord.h"
#include "CATIGSMUseProceduralView.h"
// structure SDD  [C] CATStrUseItf
#include "CATISddUseProductFactory.h"
#include "CATISddUseProductMember.h"
#include "CATISddUseMember.h"
#include "CATIStrUseCategoryMngt.h"
#include "CATIStrUseMaterialMngt.h"
#include "CATIStrUseProfileType.h"
#include "CATIStrUseProfilePtPt.h"
#include "CATIStrUseSectionMngt.h"
#include "CATStrUseProfileCreationMode.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>

using namespace HWOSMD;

static CATUnicodeString U(const std::string &s) { return CATUnicodeString(s.c_str()); }
static std::string S(const CATUnicodeString &u) { return std::string(u.ConvertToChar()); }
static std::string Env(const char *n, const char *d) { const char *v = getenv(n); return (v && *v) ? std::string(v) : std::string(d); }
static std::string Load(const std::string &p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }

std::string HWOSmdCatia::WorkDir() { std::string w = Env("HWO_SUPP_WORKDIR", ""); if (!w.empty()) return w; return Env("TEMP", "."); }
void HWOSmdCatia::ShowText(const std::string &iTitle, const std::string &iText)
{
  CATApplicationFrame *pFrame = CATApplicationFrame::GetFrame();
  std::string t = iText.size() > 6000 ? iText.substr(0, 6000) + "\n... (full text in the report file)" : iText;
  CATDlgNotify *pN = new CATDlgNotify(pFrame ? pFrame->GetMainWindow() : NULL, "HWOSmdNotify", CATDlgNfyInformation);
  pN->DisplayBlocked(U(t), U(iTitle));
  pN->RequestDelayedDestruction();
}

// ============================================================================================================
// Init
// ============================================================================================================
HRESULT HWOSmdCatia::Init(HWOSmdContext &ctx, HWOSmdLog &log)
{
  CATUnicodeString msg;
  if (FAILED(HWOSmdSddNav::GetActiveRootProduct(ctx.spRoot, msg))) { log.Err(S(msg)); return E_FAIL; }      // [E] top occurrence of the UI-active path
  CATISddUseProductFactory_var spFact = ctx.spRoot;
  if (!spFact) { log.Err("the active root is not an SDD assembly (CATISddUseProductFactory not implemented) — open the SDD assembly of the zone"); return E_FAIL; }
  std::string refTitle = Env("HWO_SUPP_REF_PRODUCT", "HWO_SUPP_Ref");
  ctx.spRefOcc = ctx.spRoot;
  CATIPLMNavOccurrence_var spOcc;
  if (SUCCEEDED(HWOSmdSddNav::FindProductFromTitle(ctx.spRoot, U(refTitle), spOcc)) && !!spOcc) ctx.spRefOcc = spOcc;
  if (FAILED(HWOSmdSddNav::GetMechanicalPart(ctx.spRefOcc, ctx.spRefPart)) || !ctx.spRefPart) {
    log.Err("no 3D part for the support reference geometry: create a 3D shape product titled '" + refTitle + "' under the SDD root"); return E_FAIL; }
  // rule book (OUT-223) and Personal Setting
  ctx.bookPath = Env("HWO_SUPP_RULE", "");
  std::string err;
  if (ctx.bookPath.empty() || !HWOSRL::ReadBook(ctx.bookPath, ctx.book, err)) { log.Err("rule book not read (%HWO_SUPP_RULE%): " + (err.empty() ? std::string("variable not set") : err)); return E_FAIL; }
  ctx.settingPath = Env("HWO_SUPP_SETTING", "");
  if (!ctx.settingPath.empty()) SettingsFromText(Load(ctx.settingPath), ctx.settings);
  log.Info("rule book " + ctx.bookPath + " (" + std::to_string(ctx.book.areas.size()) + " areas), setting " + (ctx.settingPath.empty() ? std::string("default") : ctx.settingPath) +
           ", area " + ctx.settings.area + ", zone " + ctx.settings.zone + ", code " + ctx.settings.code);
  return S_OK;
}

// ============================================================================================================
// Runs (pipes / trays)
// ============================================================================================================
struct HM { double r[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 }, t[3] = { 0, 0, 0 }; };
static HM Mul(const HM &a, const HM &b)
{
  HM o;
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) o.r[i * 3 + j] = a.r[i * 3] * b.r[j] + a.r[i * 3 + 1] * b.r[3 + j] + a.r[i * 3 + 2] * b.r[6 + j];
    o.t[i] = a.r[i * 3] * b.t[0] + a.r[i * 3 + 1] * b.t[1] + a.r[i * 3 + 2] * b.t[2] + a.t[i];
  }
  return o;
}
static V3 Apply(const HM &m, double x, double y, double z)
{ return V3(m.r[0] * x + m.r[1] * y + m.r[2] * z + m.t[0], m.r[3] * x + m.r[4] * y + m.r[5] * z + m.t[1], m.r[6] * x + m.r[7] * y + m.r[8] * z + m.t[2]); }
static HM FromCAT(const CATMathTransformation &T)
{ double c[12]; T.GetCoefficients(c, 12); HM m; for (int i = 0; i < 9; ++i) m.r[i] = c[i]; m.t[0] = c[9]; m.t[1] = c[10]; m.t[2] = c[11]; return m; }   // [C] ; [E] coefficient layout (as HWOPipeInstDwg v01)
static HM AbsPosition(CATIPLMNavOccurrence *iOcc)                                                               // [D] product of instance positions
{
  HM acc; CATIPLMNavOccurrence *cur = iOcc; if (cur) cur->AddRef();
  while (cur) {
    CATIPLMNavInstance *inst = NULL;
    if (SUCCEEDED(cur->GetRelatedInstance(inst)) && inst) {
      CATIMovable *mv = NULL;
      if (SUCCEEDED(inst->QueryInterface(IID_CATIMovable, (void **)&mv)) && mv) { CATIMovable_var ctx; acc = Mul(FromCAT(mv->GetPosition(ctx)), acc); mv->Release(); }   // [C]
      inst->Release();
    }
    CATIPLMNavOccurrence *f = NULL; cur->GetFather(f); cur->Release(); cur = f;
  }
  return acc;
}
static std::string ParmText(CATICkeParm *p)
{
  if (!p) return "";
  std::string v = S(p->Show());                                                                                // [C]
  if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
  return v;
}
// attribute names of the project data model  [E] defaults; override with %HWO_SUPP_ATTRMAP% = "ND=..;OD=..;SPEC=..;SYSTEM=..;LINE=..;INSUL=..;WIDTH=..;HEIGHT=..;LENGTH=.."
static std::map<std::string, std::string> AttrMap()
{
  std::map<std::string, std::string> m = { { "ND", "V_NominalSize" }, { "OD", "V_OutsideDiameter" }, { "SPEC", "V_Specification" }, { "SYSTEM", "V_SystemCode" },
    { "LINE", "V_LineID" }, { "INSUL", "V_InsulationThickness" }, { "WIDTH", "V_Width" }, { "HEIGHT", "V_Height" }, { "LENGTH", "V_Length" } };
  std::string e = Env("HWO_SUPP_ATTRMAP", ""); std::stringstream ss(e); std::string kv;
  while (std::getline(ss, kv, ';')) { size_t q = kv.find('='); if (q != std::string::npos) m[kv.substr(0, q)] = kv.substr(q + 1); }
  return m;
}
static void ReadAttrs(CATBaseUnknown *iInst, std::map<std::string, std::string> &o, std::string &id, std::string &allNames)
{
  CATIPipAttrAccess *aa = NULL; if (iInst) iInst->QueryInterface(IID_CATIPipAttrAccess, (void **)&aa);
  CATListOfCATUnicodeString pn, pv; CATIPLMNavEntity *ent = NULL;
  if (iInst && SUCCEEDED(iInst->QueryInterface(IID_CATIPLMNavEntity, (void **)&ent)) && ent) { ent->GetPublicAttributes(pn, pv); ent->Release(); }   // [C]
  for (auto &m : AttrMap()) {
    std::string val;
    if (aa) { CATICkeParm *p = NULL; CATUnicodeString nm = U(m.second); if (SUCCEEDED(aa->GetAttrValue(p, nm)) && p) { val = ParmText(p); p->Release(); } }   // [C]
    if (val.empty()) for (int i = 1; i <= pn.Size() && i <= pv.Size(); ++i) if (S(pn[i]) == m.second) { val = S(pv[i]); break; }
    if (!val.empty()) o[m.first] = val;
  }
  if (aa && allNames.empty()) { CATListValCATUnicodeString nn; if (SUCCEEDED(aa->ListAttributeNames(nn))) for (int i = 1; i <= nn.Size(); ++i) allNames += S(nn[i]) + " "; }   // [C] for the report
  if (aa) aa->Release();
  for (int i = 1; i <= pn.Size() && i <= pv.Size(); ++i) {
    if (S(pn[i]) == "PLM_ExternalID") id = S(pv[i]);
    if (allNames.find("(PLM)") == std::string::npos && i == 1) allNames += "(PLM) ";
  }
  for (int i = 1; i <= pn.Size() && i <= pv.Size(); ++i) o["@" + S(pn[i])] = S(pv[i]);
}
static bool IsTray(const std::map<std::string, std::string> &a)
{
  // [E] trays recognised by a public attribute value containing %HWO_TRAY_MATCH% (default "Tray": PLM type / discipline / name)
  std::string key = Env("HWO_TRAY_MATCH", "Tray");
  for (auto &kv : a) if (kv.first[0] == '@' && kv.second.find(key) != std::string::npos) return true;
  return false;
}
static void Walk(CATIPLMNavOccurrence *occ, std::vector<Run> &runs, HWOSmdLog &log, int depth, std::string &names, int &noAttr)
{
  if (!occ || depth > 30) return;
  CATIPLMNavInstance *inst = NULL; occ->GetRelatedInstance(inst);
  if (inst) {
    std::map<std::string, std::string> a; std::string id; ReadAttrs(inst, a, id, names);
    bool tray = IsTray(a);
    CATIPipPipeInstance *pipe = NULL;
    Run r; r.kind = tray ? HWOSRL::RUN_TRAY : HWOSRL::RUN_PIPE; r.id = id;
    HM abs = AbsPosition(occ);
    if (SUCCEEDED(inst->QueryInterface(IID_CATIPipPipeInstance, (void **)&pipe)) && pipe) {                     // pipe, and trays routed like pipes [E]
      CATBaseUnknown *ref = NULL; CATIPipRigidPipeReference *rr = NULL;
      if (SUCCEEDED(pipe->GetReference(ref)) && ref && SUCCEEDED(ref->QueryInterface(IID_CATIPipRigidPipeReference, (void **)&rr)) && rr) {
        CATLISTP(CATMathPoint) nodes;
        if (SUCCEEDED(rr->GetCoordinateofNode(nodes, NULL)))                                                    // [C] ; [E] NULL context = reference coordinates
          for (int i = 1; i <= nodes.Size(); ++i) if (nodes[i]) { r.pts.push_back(Apply(abs, nodes[i]->GetX(), nodes[i]->GetY(), nodes[i]->GetZ())); delete nodes[i]; }
        rr->Release();
      }
      if (ref) ref->Release();
      CATBaseUnknown *lg = NULL;
      if (a.find("LINE") == a.end() && SUCCEEDED(pipe->GetLogicalObject(lg)) && lg) { CATIAlias *al = NULL; if (SUCCEEDED(lg->QueryInterface(IID_CATIAlias, (void **)&al)) && al) { a["LINE"] = S(al->GetAlias()); al->Release(); } lg->Release(); }
      pipe->Release();
    } else if (tray && a.count("LENGTH")) {
      // straight tray segment without routing interface: local X axis from 0 to LENGTH   [E]
      double L = atof(a["LENGTH"].c_str()); r.pts.push_back(Apply(abs, 0, 0, 0)); r.pts.push_back(Apply(abs, L, 0, 0));
    }
    if (r.pts.size() >= 2) {
      r.nd = atoi(a["ND"].c_str()); r.od = atof(a[tray ? "WIDTH" : "OD"].c_str()); r.h = tray ? atof(a["HEIGHT"].c_str()) : 0; r.insul = atof(a["INSUL"].c_str());
      r.spec = a["SPEC"]; r.system = a["SYSTEM"]; r.line = a["LINE"];
      if (r.id.empty()) r.id = "occ" + std::to_string(runs.size() + 1);
      if (!tray && r.od <= 0 && r.nd > 0) { static const double odT[][2] = { { 15, 21.7 }, { 20, 27.2 }, { 25, 34 }, { 32, 42.7 }, { 40, 48.6 }, { 50, 60.5 }, { 65, 76.3 }, { 80, 89.1 }, { 90, 101.6 }, { 100, 114.3 },
        { 125, 139.8 }, { 150, 165.2 }, { 200, 216.3 }, { 250, 267.4 }, { 300, 318.5 }, { 350, 355.6 }, { 400, 406.4 }, { 450, 457.2 }, { 500, 508 }, { 550, 558.8 }, { 600, 609.6 } };   // JIS SGP/STPG OD [A]
        for (auto &e : odT) if ((int)e[0] == r.nd) r.od = e[1]; }
      if (r.od <= 0 || (!tray && r.nd <= 0)) ++noAttr;
      runs.push_back(r);
    }
    inst->Release();
  }
  CATListPtrCATIPLMNavOccurrence kids;
  if (SUCCEEDED(occ->ListChildren(kids))) for (int i = 1; i <= kids.Size(); ++i) if (kids[i]) { Walk(kids[i], runs, log, depth + 1, names, noAttr); kids[i]->Release(); }
}
HRESULT HWOSmdCatia::ReadRuns(HWOSmdContext &ctx, std::vector<Run> &oRuns, HWOSmdLog &log)
{
  oRuns.clear(); std::string names; int noAttr = 0;
  Walk((CATIPLMNavOccurrence *)ctx.spRoot, oRuns, log, 0, names, noAttr);
  int nt = 0; for (auto &r : oRuns) if (r.kind == HWOSRL::RUN_TRAY) ++nt;
  log.Info("runs: " + std::to_string(oRuns.size() - nt) + " pipes, " + std::to_string(nt) + " trays");
  if (noAttr) log.Warn(std::to_string(noAttr) + " runs without N/D / OD / width — check %HWO_SUPP_ATTRMAP%. Attributes seen: " + names);
  std::ofstream(WorkDir() + "/HWO_SUPP_runs.hrun") << RunsToText(oRuns);                                  // offline re-run with hwo_smd_check
  return oRuns.empty() ? S_FALSE : S_OK;
}
static std::string IdOf(CATBaseUnknown *o)
{
  CATIPLMNavEntity *ent = NULL; std::string id;
  if (o && SUCCEEDED(o->QueryInterface(IID_CATIPLMNavEntity, (void **)&ent)) && ent) {
    CATListOfCATUnicodeString pn, pv; ent->GetPublicAttributes(pn, pv); ent->Release();
    for (int i = 1; i <= pn.Size() && i <= pv.Size(); ++i) if (S(pn[i]) == "PLM_ExternalID") id = S(pv[i]);
  }
  return id;
}
void HWOSmdCatia::SelectedRunIds(std::vector<std::string> &oIds, std::vector<V3> &oNear)
{
  oIds.clear(); oNear.clear();
  CATFrmEditor *ed = CATFrmEditor::GetCurrentEditor(); if (!ed) return;
  CATCSO *cso = ed->GetCSO(); if (!cso || cso->GetSize() < 1) return;
  cso->InitElementList();                                                                                    // [C]
  for (CATPathElement *p = (CATPathElement *)cso->NextElement(); p; p = (CATPathElement *)cso->NextElement()) {   // [D] CSO elements are CATPathElement
    p->InitToLeafElement();
    for (CATBaseUnknown *o = p->NextFatherElement(); o; o = p->NextFatherElement()) {
      CATIPLMNavOccurrence *occ = NULL;
      if (SUCCEEDED(o->QueryInterface(IID_CATIPLMNavOccurrence, (void **)&occ)) && occ) {
        CATIPLMNavInstance *inst = NULL; std::string id;
        if (SUCCEEDED(occ->GetRelatedInstance(inst)) && inst) { id = IdOf(inst); inst->Release(); }
        occ->Release();
        if (!id.empty()) { if (std::find(oIds.begin(), oIds.end(), id) == oIds.end()) oIds.push_back(id); break; }
      }
    }
  }
}

// ============================================================================================================
// Supports stored in the reference part
// ============================================================================================================
// visitor collecting String parameters named "<support>_Data"                                               [C] CATIVisitor::Visit ; [E] TIE / BOA of the visitor
class HWOSmdDataVisitor : public CATBaseUnknown
{
  CATDeclareClass;
public:
  std::vector<CATICkeParm_var> found;
  HRESULT Visit(CATBaseUnknown *iObj)
  {
    CATICkeParm_var p = iObj;
    if (!!p) { std::string n = S(p->Name()); if (n.size() > 5 && n.compare(n.size() - 5, 5, "_Data") == 0) found.push_back(p); }   // [C] Name()
    return S_OK;
  }
  int SpecialDataNeeded() { return 0; }
  HRESULT VisitPublisherForRecursion(CATIParmPublisher_var &) { return S_OK; }
};
CATImplementClass(HWOSmdDataVisitor, Implementation, CATBaseUnknown, CATNull);
#include "TIE_CATIVisitor.h"
TIE_CATIVisitor(HWOSmdDataVisitor);

static std::vector<CATICkeParm_var> DataParms(HWOSmdContext &ctx)
{
  HWOSmdDataVisitor *v = new HWOSmdDataVisitor;
  CATIParmPublisher_var pub = ctx.spRefPart;                                                                  // [E] parameter publisher on the mechanical part
  CATIVisitor *iv = NULL;
  if (!!pub && SUCCEEDED(v->QueryInterface(IID_CATIVisitor, (void **)&iv)) && iv) { pub->VisitChildren(iv, 1); iv->Release(); }   // [C] VisitChildren(CATIVisitor*,int)
  std::vector<CATICkeParm_var> r = v->found; v->Release();
  return r;
}
HRESULT HWOSmdCatia::LoadSupports(HWOSmdContext &ctx, std::vector<Support> &oSups, HWOSmdLog &log)
{
  oSups.clear();
  for (auto &p : DataParms(ctx)) {
    Support s; std::string err;
    if (FromText(ParmText(p), s, err)) oSups.push_back(s); else log.Warn("support data " + S(p->Name()) + " not readable: " + err);
  }
  log.Info(std::to_string(oSups.size()) + " supports in the reference part");
  return S_OK;
}
void HWOSmdCatia::SelectedSupportNames(std::vector<std::string> &oNames)
{
  oNames.clear();
  CATFrmEditor *ed = CATFrmEditor::GetCurrentEditor(); if (!ed) return;
  CATCSO *cso = ed->GetCSO(); if (!cso || cso->GetSize() < 1) return;
  cso->InitElementList();
  for (CATPathElement *p = (CATPathElement *)cso->NextElement(); p; p = (CATPathElement *)cso->NextElement()) {
    p->InitToLeafElement();
    for (CATBaseUnknown *o = p->NextFatherElement(); o; o = p->NextFatherElement()) {
      std::string n;
      CATISddUseProductMember_var pm = o; CATISddUseMember_var f;
      if (!!pm && SUCCEEDED(pm->GetMember(f)) && !!f) { CATIAlias_var al = f; if (!!al) n = S(al->GetAlias()); }   // [E] member alias == SetName
      if (n.empty()) { CATIAlias_var al = o; if (!!al) n = S(al->GetAlias()); }
      if (n.compare(0, 9, "HWO_SUPP_") == 0) n = n.substr(9);
      size_t u = n.rfind('_'); if (u != std::string::npos && (n.find("_SPAN") == u || n.find("_LEG") == u || n.find("_BRACE") == u || n.find("_HEAD") == u)) n = n.substr(0, u);
      if (!n.empty() && n.find('-') != std::string::npos) { if (std::find(oNames.begin(), oNames.end(), n) == oNames.end()) oNames.push_back(n); break; }
    }
  }
}

// ============================================================================================================
// Apply / Remove
// ============================================================================================================
static CATUnicodeString Alias(const CATBaseUnknown_var &o) { CATIAlias_var a = o; return !a ? CATUnicodeString() : a->GetAlias(); }
static bool DeleteEntity(const CATBaseUnknown_var &o)
{
  CATIUseEntity_var e = o; CATBoolean can = FALSE;                                                            // [E] occurrences deletable this way (HWOStairGen D9)
  return !!e && SUCCEEDED(DataCommonProtocolServices::CanDelete(e, can)) && can && SUCCEEDED(DataCommonProtocolServices::Delete(e));
}
static CATIMmiMechanicalFeature_var FindSet(HWOSmdContext &ctx, const std::string &name)
{
  CATIPartRequest_var rq = ctx.spRefPart; CATListValCATBaseUnknown_var sets;                                 // [C] GetSurfBodies (HWOStairGen pattern)
  CATUnicodeString view("MfDefault3DView");
  if (!rq || FAILED(rq->GetSurfBodies(view, sets))) return NULL_var;
  for (int i = 1; i <= sets.Size(); ++i) if (S(Alias(sets[i])) == name) return CATIMmiMechanicalFeature_var(sets[i]);
  return NULL_var;
}
static std::vector<CATBaseUnknown_var> MemberProducts(HWOSmdContext &ctx, const std::string &support)
{
  std::vector<CATBaseUnknown_var> v; CATListValCATBaseUnknown_var kids;
  if (FAILED(HWOSmdSddNav::ListChildren(ctx.spRoot, kids))) return v;
  for (int i = 1; i <= kids.Size(); ++i) {
    CATISddUseProductMember_var pm = kids[i]; if (!pm) continue;
    CATISddUseMember_var f; if (FAILED(pm->GetMember(f)) || !f) continue;
    std::string n = S(Alias(f)); if (n.compare(0, support.size() + 1, support + "_") == 0) v.push_back(kids[i]);
  }
  return v;
}
static CATICkeParm_var DataParm(HWOSmdContext &ctx, const std::string &support)
{
  for (auto &p : DataParms(ctx)) if (S(p->Name()) == support + "_Data") return p;
  return NULL_var;
}
HRESULT HWOSmdCatia::Remove(HWOSmdContext &ctx, const std::string &name, HWOSmdLog &log)
{
  int n = 0;
  for (auto &m : MemberProducts(ctx, name)) if (DeleteEntity(m)) ++n;
  CATIMmiMechanicalFeature_var set = FindSet(ctx, "HWO_SUPP_" + name); if (!!set && DeleteEntity(set)) ++n;
  CATICkeParm_var dp = DataParm(ctx, name);
  if (!!dp) { CATIParmPublisher_var pub = ctx.spRefPart; if (!!pub) { CATBaseUnknown_var b = dp; pub->RemoveElement(b); ++n; } }   // [C] RemoveElement
  log.Info(name + ": " + std::to_string(n) + " objects removed");
  return n ? S_OK : S_FALSE;
}

// section name mapping HWO profile spec → SDD section catalogue name / material (%HWO_SUPP_SECTIONMAP%, csv "hwo;sdd;material")
static void SectionOf(const std::string &hwo, std::string &sec, std::string &mat)
{
  static std::map<std::string, std::pair<std::string, std::string>> map; static bool loaded = false;
  if (!loaded) { loaded = true; std::ifstream f(Env("HWO_SUPP_SECTIONMAP", "").c_str()); std::string l;
    while (std::getline(f, l)) { if (l.empty() || l[0] == '#') continue; std::stringstream ss(l); std::string a, b, c; std::getline(ss, a, ';'); std::getline(ss, b, ';'); std::getline(ss, c, ';'); map[a] = { b, c }; } }
  auto it = map.find(hwo); if (it != map.end()) { sec = it->second.first; mat = it->second.second; return; }
  // default: "/SEA75X6.SS400" → section "SEA75X6", material "SS400"                                         [A]
  std::string s = hwo; if (!s.empty() && s[0] == '/') s = s.substr(1);
  size_t d = std::string::npos; for (size_t i = 0; i + 1 < s.size(); ++i) if (s[i] == '.' && isalpha((unsigned char)s[i + 1])) d = i;
  sec = d == std::string::npos ? s : s.substr(0, d); if (mat.empty()) mat = d == std::string::npos ? "" : s.substr(d + 1);
}

static HRESULT CreatePoint(HWOSmdContext &ctx, const CATIMmiMechanicalFeature_var &set, const V3 &p, const std::string &name, CATIMmiMechanicalFeature_var &oPt)
{
  CATIMmiPrtContainer_var cont; if (FAILED(ctx.spRefPart->GetPrtContainer(cont)) || !cont) return E_FAIL;
  CATIGSMUseFactory_var gsm = cont; CATICkeParmFactory_var pf = cont;                                          // [E] / [C] factories on the spec container
  if (!gsm || !pf) return E_FAIL;
  CATUnicodeString nx("X"), ny("Y"), nz("Z");
  CATIGSMUsePointCoord_var pt = gsm->CreatePoint(pf->CreateLength(nx, p.x / 1000.0), pf->CreateLength(ny, p.y / 1000.0), pf->CreateLength(nz, p.z / 1000.0));   // [C] metres
  if (!pt) return E_FAIL;
  oPt = pt;
  CATIGSMUseProceduralView_var pv = oPt; CATIMmiMechanicalFeature_var none;
  if (!pv || FAILED(pv->InsertInProceduralView(set, FALSE, none))) return E_FAIL;                             // [C] factory never aggregates
  CATIAlias_var al = oPt; if (!!al) al->SetAlias(U(name));
  CATIUseEntity_var e = oPt; if (!!e) DataCommonProtocolServices::Update(e);
  return S_OK;
}
static HRESULT MovePoint(const CATBaseUnknown_var &pt, const V3 &p)
{
  CATIGSMUsePointCoord_var pc = pt; if (!pc) return E_FAIL;
  CATICkeParm_var x, y, z;
  if (FAILED(pc->GetCoordinates(x, y, z)) || !x || !y || !z) return E_FAIL;                                    // [C]
  x->Valuate(p.x / 1000.0); y->Valuate(p.y / 1000.0); z->Valuate(p.z / 1000.0);                                // [C] MKS
  CATIUseEntity_var e = pt; if (!!e) DataCommonProtocolServices::Update(e);
  return S_OK;
}
static HRESULT CreateMember(HWOSmdContext &ctx, const Member &m, const CATIMmiMechanicalFeature_var &a, const CATIMmiMechanicalFeature_var &b)
{
  CATISddUseProductFactory_var fact = ctx.spRoot; CATISddUseProductMember_var prod;
  if (!fact || FAILED(fact->CreateProductMember(prod)) || !prod) return E_FAIL;                               // [C] UC-SMBR
  CATISddUseMember_var mem; if (FAILED(prod->GetMember(mem)) || !mem) return E_FAIL;
  CATIStrUseCategoryMngt_var cat = mem; if (!cat) return E_FAIL;
  cat->SetCategory(U(Env("HWO_SUPP_CATEGORY", "Beam"))); cat->SetAutomaticName(FALSE); cat->SetName(U(m.name));   // category first, then name [C]
  CATIStrUseProfileType_var ty = mem; if (!ty || FAILED(ty->SetType(catStrProfilePts))) return E_FAIL;
  std::string sec, mat = m.material; SectionOf(m.section, sec, mat);
  CATIStrUseSectionMngt_var sm = mem; if (!sm || FAILED(sm->SetSectionName(U(sec)))) return E_FAIL;
  sm->SetAnchorPoint(U(m.role == ROLE_SPAN || m.role == ROLE_HEADER ? "catStrTopCenter" : "catStrWebCenter"));  // [E] anchor names (span axis = top of span)
  CATICkeParm_var ang, wo, fo;
  if (SUCCEEDED(sm->GetAngle(ang)) && !!ang) ang->Valuate(0.0);
  if (SUCCEEDED(sm->GetWebAnchorPointOffset(wo)) && !!wo) wo->Valuate(0.0);
  if (SUCCEEDED(sm->GetFlangeAnchorPointOffset(fo)) && !!fo) fo->Valuate(0.0);
  CATIStrUseProfilePtPt_var pp = mem; if (!pp) return E_FAIL;
  CATIMmiMechanicalFeature_var s = a, e = b; CATIPLMNavOccurrence_var pc = ctx.spRefOcc, mc = prod;
  if (FAILED(pp->SetStartPoint(s, pc, mc)) && FAILED(pp->SetStartPoint(s))) return E_FAIL;                    // [C] 3-arg, 1-arg fallback (HWOStairGen D3)
  if (FAILED(pp->SetEndPoint(e, pc, mc)) && FAILED(pp->SetEndPoint(e))) return E_FAIL;
  if (!mat.empty()) { CATIStrUseMaterialMngt_var mm = prod; if (!!mm) mm->SetMaterial(U(mat)); }             // on the PRODUCT [C]
  return S_OK;
}

HRESULT HWOSmdCatia::Apply(HWOSmdContext &ctx, const Support &sup, HWOSmdLog &log)
{
  const std::string setName = "HWO_SUPP_" + sup.name;
  std::vector<CATBaseUnknown_var> prods = MemberProducts(ctx, sup.name);
  CATIMmiMechanicalFeature_var set = FindSet(ctx, setName);
  // ---- fast path: same member list → move the points only (this is what "follow" changes) ----
  bool same = !!set && prods.size() == sup.members.size();
  if (same) {
    CATIMmiUseBodyContent_var bc = set; CATListValCATBaseUnknown_var feats;
    std::map<std::string, CATBaseUnknown_var> pts;
    if (!!bc && SUCCEEDED(bc->GetMechanicalFeatures(feats))) for (int i = 1; i <= feats.Size(); ++i) pts[S(Alias(feats[i]))] = feats[i];   // [C]
    for (auto &m : sup.members) if (!pts.count(m.name + "_A") || !pts.count(m.name + "_B")) same = false;
    if (same) {
      int moved = 0;
      for (auto &m : sup.members) { if (SUCCEEDED(MovePoint(pts[m.name + "_A"], m.a)) && SUCCEEDED(MovePoint(pts[m.name + "_B"], m.b))) ++moved; }
      CATICkeParm_var dp = DataParm(ctx, sup.name); if (!!dp) { CATUnicodeString t = U(ToText(sup)); dp->Valuate(t); }   // [C] Valuate(CATUnicodeString&)
      log.Info(sup.name + ": " + std::to_string(moved) + " members re-placed (" + StatusName(sup.status) + ")");
      return moved == (int)sup.members.size() ? S_OK : S_FALSE;
    }
  }
  // ---- full (re)build ----
  if (!!set || !prods.empty()) Remove(ctx, sup.name, log);
  CATIMmiPrtContainer_var cont; if (FAILED(ctx.spRefPart->GetPrtContainer(cont)) || !cont) { log.Err("reference part container"); return E_FAIL; }
  CATIMmiUseSetFactory_var sf = cont;                                                                          // [C]
  if (!sf || FAILED(sf->CreateGeometricalSet(U(setName), ctx.spRefPart, set, -1)) || !set) { log.Err(sup.name + ": geometrical set not created"); return E_FAIL; }
  int ok = 0;
  CATTry {
    for (auto &m : sup.members) {
      CATIMmiMechanicalFeature_var a, b;
      if (FAILED(CreatePoint(ctx, set, m.a, m.name + "_A", a)) || FAILED(CreatePoint(ctx, set, m.b, m.name + "_B", b))) { log.Err(m.name + ": points"); continue; }
      if (FAILED(CreateMember(ctx, m, a, b))) { log.Err(m.name + ": SDD member (section " + m.section + ") — check %HWO_SUPP_SECTIONMAP%"); continue; }
      ++ok;
    }
  } CATCatch(CATError, e) { log.Err(sup.name + ": exception while building the members"); } CATEndTry;
  // data parameter (request, relates, ancillaries, production info)
  CATICkeParmFactory_var pf = cont; CATIParmPublisher_var pub = ctx.spRefPart;
  if (!!pf && !!pub) { CATICkeParm_var dp = pf->CreateString(U(sup.name + "_Data"), U(ToText(sup))); if (!!dp) { CATBaseUnknown_var b = dp; pub->AppendElement(b); } }   // [C] CreateString + AppendElement
  else log.Warn(sup.name + ": data parameter not stored (no parameter publisher on the reference part) [E]");
  log.Info(sup.name + ": " + std::to_string(ok) + "/" + std::to_string(sup.members.size()) + " members built, " + std::to_string(sup.anc.size()) + " ancillaries recorded");
  return ok == (int)sup.members.size() ? S_OK : S_FALSE;
}

HRESULT HWOSmdCatia::UpdateAll(HWOSmdContext &ctx)
{
  HRESULT hr = E_FAIL;
  CATTry { hr = HWOSmdSddNav::UpdateAll(ctx.spRoot); } CATCatch(CATError, e) { hr = E_FAIL; } CATEndTry;
  return hr;
}

int HWOSmdCatia::FollowAll(HWOSmdContext &ctx, const std::vector<std::string> &only, HWOSmdLog &log)
{
  std::vector<Support> sups; std::vector<Run> runs;
  LoadSupports(ctx, sups, log); ReadRuns(ctx, runs, log);
  int n = 0; std::vector<Support> changed;
  for (auto &s : sups) {
    if (!only.empty() && std::find(only.begin(), only.end(), s.name) == only.end()) continue;
    if (!NeedsFollow(s, runs)) { if (!only.empty()) log.Info(s.name + ": up to date"); continue; }
    Result r = Follow(ctx.book, s, runs, ctx.settings);
    for (auto &m : r.msgs) log.Info(m);
    if (!r.ok) { log.Err(s.name + ": follow failed"); continue; }
    if (r.sup.status == ST_ORPHAN) { log.Warn(s.name + ": orphan — not changed"); continue; }
    if (SUCCEEDED(Apply(ctx, r.sup, log))) { ++n; changed.push_back(r.sup); }
  }
  if (n) UpdateAll(ctx);
  std::ofstream(WorkDir() + "/HWO_SUPP_NC.csv") << NcCsv(changed);
  log.Info(std::to_string(n) + " supports followed their pipes / trays");
  return n;
}
