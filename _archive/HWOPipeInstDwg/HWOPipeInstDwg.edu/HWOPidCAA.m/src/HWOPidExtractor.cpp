// HWOPidExtractor.cpp (v01) — CATIA → HWOPID::Model / Grid. See HWOPidCatia.h for the tags.
#include "HWOPidCatia.h"
// Drafting  [C] DraftingUseItf
#include "CATIDftDrawing.h"
#include "CATIDftSheet.h"
#include "CATIDftView.h"
#include "CATIDftGenerSpec.h"
#include "CATDftDrawingPLMServices.h"
#include "CATIUnknownList.h"
// PLM / product  [C] CATPLMComponentInterfaces, PLMModelerBaseInterfaces
#include "CATFrmEditor.h"
#include "CATPLMComponentInterfacesServices.h"
#include "CATIPLMComponent.h"
#include "CATIPsiRepresentationReference.h"
#include "CATIPLMNavOccurrence.h"
#include "CATIPLMNavInstance.h"
#include "CATIPLMNavEntity.h"
#include "CATIMovable.h"
#include "CATMathTransformation.h"
#include "CATMathPoint.h"
#include "CATMathVector.h"
#include "CATIAlias.h"
// Piping  [C] CATPipeTubeDesignUseItf
#include "CATIPipPipeInstance.h"
#include "CATIPipRigidPipeReference.h"
#include "CATIPipPartInstance.h"
#include "CATIPipPartReference.h"
#include "CATIPipPipingPortRef.h"
#include "CATIPipSupportInstance.h"
#include "CATIPipEquipmentInstance.h"
#include "CATIPipAttrAccess.h"
// Knowledge  [C]
#include "CATICkeParm.h"
// SRS  [C] CATSrsUseItf
#include "CATSrsUseInstantiateService.h"
#include "CATISrsUseCoordinateConverter.h"
#include "CATUnicodeString.h"
#include <cstdlib>
#include <cstdio>
#include <cmath>

using namespace HWOPID;

// ---------- 3x4 affine matrix (row-major rotation + translation) ----------
struct HM { double r[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 }, t[3] = { 0, 0, 0 }; };
static HM Mul(const HM &a, const HM &b)    // a * b (apply b first)
{
  HM o;
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) o.r[i * 3 + j] = a.r[i * 3] * b.r[j] + a.r[i * 3 + 1] * b.r[3 + j] + a.r[i * 3 + 2] * b.r[6 + j];
    o.t[i] = a.r[i * 3] * b.t[0] + a.r[i * 3 + 1] * b.t[1] + a.r[i * 3 + 2] * b.t[2] + a.t[i];
  }
  return o;
}
static V3 Apply(const HM &m, double x, double y, double z)
{
  return V3(m.r[0] * x + m.r[1] * y + m.r[2] * z + m.t[0], m.r[3] * x + m.r[4] * y + m.r[5] * z + m.t[1], m.r[6] * x + m.r[7] * y + m.r[8] * z + m.t[2]);
}
static HM FromCAT(const CATMathTransformation &T)
{
  // [C] CATMathTransformation::GetCoefficients(double[], CATLONG32) ; [E] layout = 9 rotation coefficients (row-major) then 3 translation (mm)
  double c[12]; T.GetCoefficients(c, 12);
  HM m; for (int i = 0; i < 9; ++i) m.r[i] = c[i]; m.t[0] = c[9]; m.t[1] = c[10]; m.t[2] = c[11];
  return m;
}

// Absolute position of an occurrence = product of instance positions from the root  [D]
static HM AbsPosition(CATIPLMNavOccurrence *iOcc)
{
  HM acc;
  CATIPLMNavOccurrence *cur = iOcc; if (cur) cur->AddRef();
  while (cur) {
    CATIPLMNavInstance *inst = NULL;
    if (SUCCEEDED(cur->GetRelatedInstance(inst)) && inst) {                    // [C]
      CATIMovable *mv = NULL;
      if (SUCCEEDED(inst->QueryInterface(IID_CATIMovable, (void **)&mv)) && mv) {
        CATIMovable_var ctx;                                                    // NULL_var = relative to the father  [E]
        CATMathTransformation T = mv->GetPosition(ctx);                          // [C] CATIMovable::GetPosition(CATIMovable_var&)
        acc = Mul(FromCAT(T), acc);
        mv->Release();
      }
      inst->Release();
    }
    CATIPLMNavOccurrence *f = NULL;
    cur->GetFather(f);                                                         // [C]
    cur->Release(); cur = f;
  }
  return acc;
}

static std::string ParmText(CATICkeParm *p)
{
  if (!p) return "";
  CATUnicodeString s = p->Show();                                             // [C] CATICkeParm::Show()
  std::string v = s.ConvertToChar();
  if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
  return v;
}

// Mapped attributes: CATIPipAttrAccess first, then PLM public attributes (same names)  [C] / [E] where the interface is implemented
static void ReadAttrs(CATBaseUnknown *iInst, const Rule &R, Item &it)
{
  CATIPipAttrAccess *aa = NULL;
  if (iInst) iInst->QueryInterface(IID_CATIPipAttrAccess, (void **)&aa);
  CATListOfCATUnicodeString pn, pv;
  CATIPLMNavEntity *ent = NULL;
  if (iInst && SUCCEEDED(iInst->QueryInterface(IID_CATIPLMNavEntity, (void **)&ent)) && ent) { ent->GetPublicAttributes(pn, pv); ent->Release(); }   // [C]
  for (auto &m : R.attrMap) {
    std::string val;
    if (aa) {
      CATICkeParm *p = NULL; CATUnicodeString nm(m.second.c_str());
      if (SUCCEEDED(aa->GetAttrValue(p, nm)) && p) { val = ParmText(p); p->Release(); }   // [C] GetAttrValue(CATICkeParm*&, CATUnicodeString&)
    }
    if (val.empty()) for (int i = 1; i <= pn.Size() && i <= pv.Size(); ++i) if (std::string(pn[i].ConvertToChar()) == m.second) { val = pv[i].ConvertToChar(); break; }
    if (!val.empty()) it.attr[m.first] = val;
  }
  if (aa) aa->Release();
  if (it.attr.count("OD")) { it.od = atof(it.attr["OD"].c_str()); }        // "114.3mm" → 114.3
  for (int i = 1; i <= pn.Size() && i <= pv.Size(); ++i) if (std::string(pn[i].ConvertToChar()) == "PLM_ExternalID") { it.id = pv[i].ConvertToChar(); break; }
}

static void Walk(CATIPLMNavOccurrence *occ, const Rule &R, Model &M, HWOPidLog &log, int depth)
{
  if (!occ || depth > 30) return;
  CATIPLMNavInstance *inst = NULL;
  occ->GetRelatedInstance(inst);
  if (inst) {
    Item it; it.id = "occ" + std::to_string(M.items.size() + 1);
    HM abs = AbsPosition(occ);
    CATIPipPipeInstance *pipe = NULL; CATIPipPartInstance *part = NULL; CATIPipSupportInstance *sup = NULL; CATIPipEquipmentInstance *eq = NULL;
    bool ok = false;
    if (SUCCEEDED(inst->QueryInterface(IID_CATIPipPipeInstance, (void **)&pipe)) && pipe) {
      it.kind = K_PIPE;
      CATBaseUnknown *ref = NULL; CATIPipRigidPipeReference *rr = NULL;
      if (SUCCEEDED(pipe->GetReference(ref)) && ref && SUCCEEDED(ref->QueryInterface(IID_CATIPipRigidPipeReference, (void **)&rr)) && rr) {
        CATLISTP(CATMathPoint) nodes;
        if (SUCCEEDED(rr->GetCoordinateofNode(nodes, NULL))) {                  // [C] ; [E] NULL context = reference coordinates
          for (int i = 1; i <= nodes.Size(); ++i) if (nodes[i]) { it.pts.push_back(Apply(abs, nodes[i]->GetX(), nodes[i]->GetY(), nodes[i]->GetZ())); delete nodes[i]; }
          ok = it.pts.size() >= 2;
        }
        rr->Release();
      } else log.Warn("pipe without rigid pipe reference (flexible pipe not supported in v01)");
      if (ref) ref->Release();
      CATBaseUnknown *lg = NULL;                                                // line name fallback: logical line alias  [C] GetLogicalObject
      if (SUCCEEDED(pipe->GetLogicalObject(lg)) && lg) { CATIAlias *al = NULL; if (SUCCEEDED(lg->QueryInterface(IID_CATIAlias, (void **)&al)) && al) { it.attr["LINE"] = al->GetAlias().ConvertToChar(); al->Release(); } lg->Release(); }
      pipe->Release();
    } else if (SUCCEEDED(inst->QueryInterface(IID_CATIPipSupportInstance, (void **)&sup)) && sup) {
      it.kind = K_SUPPORT; it.pts.push_back(Apply(abs, 0, 0, 0)); ok = true; sup->Release();
    } else if (SUCCEEDED(inst->QueryInterface(IID_CATIPipEquipmentInstance, (void **)&eq)) && eq) {
      it.kind = K_EQUIPMENT; it.pts.push_back(Apply(abs, 0, 0, 0)); ok = true; eq->Release();
    } else if (SUCCEEDED(inst->QueryInterface(IID_CATIPipPartInstance, (void **)&part)) && part) {
      it.kind = K_PART; it.pts.push_back(Apply(abs, 0, 0, 0)); ok = true;
      CATIPipPartReference *pr = NULL;
      if (SUCCEEDED(part->GetReference(pr)) && pr) {
        CATUnicodeString st; if (SUCCEEDED(pr->GetSubTypePart(st))) { it.subType = st.ConvertToChar(); for (auto &c : it.subType) c = (char)toupper((unsigned char)c); }   // [C]
        CATLISTP(CATIPipPipingPortRef) ports;
        if (SUCCEEDED(pr->ListPorts(ports)))                                     // [C]
          for (int i = 1; i <= ports.Size(); ++i) if (ports[i]) {
            CATMathPoint *pp = NULL; CATMathVector *d1 = NULL, *d2 = NULL;
            if (SUCCEEDED(ports[i]->GetConstraintElements(pp, d1, d2)) && pp) it.pts.push_back(Apply(abs, pp->GetX(), pp->GetY(), pp->GetZ()));   // [C] ; [E] ownership
            delete pp; delete d1; delete d2; ports[i]->Release();
          }
        pr->Release();
      }
      part->Release();
    }
    if (ok) { ReadAttrs(inst, R, it); M.items.push_back(it); }
    inst->Release();
  }
  CATListPtrCATIPLMNavOccurrence kids;
  if (SUCCEEDED(occ->ListChildren(kids)))                                     // [C]
    for (int i = 1; i <= kids.Size(); ++i) if (kids[i]) { Walk(kids[i], R, M, log, depth + 1); kids[i]->Release(); }
}

HRESULT HWOPidExtractor::CurrentDrawing(CATIDftDrawing *&oDrawing, HWOPidLog &log)
{
  oDrawing = NULL;
  CATFrmEditor *ed = CATFrmEditor::GetCurrentEditor();                        // [C]
  if (!ed) { log.Err("no current editor"); return E_FAIL; }
  CATListPtrCATIPLMComponent roots;
  if (FAILED(CATPLMComponentInterfacesServices::GetEditedRootPLMComponents(ed, roots))) { log.Err("no edited PLM component"); return E_FAIL; }   // [C]
  for (int i = 1; i <= roots.Size() && !oDrawing; ++i) {
    if (!roots[i]) continue;
    CATIPsiRepresentationReference *rep = NULL;
    if (SUCCEEDED(roots[i]->QueryInterface(IID_CATIPsiRepresentationReference, (void **)&rep)) && rep) {
      CATDftDrawingPLMServices::GetDrawingRoot(rep, &oDrawing);                 // [C]
      rep->Release();
    }
  }
  for (int i = 1; i <= roots.Size(); ++i) if (roots[i]) roots[i]->Release();
  if (!oDrawing) { log.Err("open the installation drawing in the Drafting app first (no drawing in the current editor)"); return E_FAIL; }
  return S_OK;
}

HRESULT HWOPidExtractor::SeedView(CATIDftSheet *iSheet, CATIDftView *&oSeed, CATIUnknownList *&oLinks, CATIPLMNavOccurrence *&oRoot, HWOPidLog &log)
{
  oSeed = NULL; oLinks = NULL; oRoot = NULL;
  CATIUnknownList *views = NULL;
  if (!iSheet || FAILED(iSheet->GetViews(&views)) || !views) { log.Err("active sheet has no views"); return E_FAIL; }   // [C]
  unsigned int n = 0; views->Count(&n);
  for (unsigned int i = 0; i < n && !oSeed; ++i) {
    IUnknown *u = NULL; if (FAILED(views->Item(i, &u)) || !u) continue;
    CATIDftView *v = NULL;
    if (SUCCEEDED(u->QueryInterface(IID_CATIDftView, (void **)&v)) && v) {
      CATIDftGenerSpec *gs = NULL;
      if (SUCCEEDED(v->GetGenerSpec(&gs)) && gs) {                            // [C] only generative views have a GenerSpec
        CATIUnknownList *links = NULL; CATIPLMNavOccurrence *root = NULL;
        if (SUCCEEDED(gs->GetGenViewLinks(&links)) && links && SUCCEEDED(gs->GetRootOccurrence(&root)) && root) { oSeed = v; v->AddRef(); oLinks = links; oRoot = root; }
        else { if (links) links->Release(); if (root) root->Release(); }
        gs->Release();
      }
      v->Release();
    }
    u->Release();
  }
  views->Release();
  if (!oSeed) { log.Err("no generative view on the active sheet: create one front view of the piping product first (New Drawing from 3D / Front View) — it is used as the 3D link (seed)"); return E_FAIL; }
  return S_OK;
}

HRESULT HWOPidExtractor::Extract(CATIPLMNavOccurrence *iRoot, const Rule &R, Model &M, HWOPidLog &log)
{
  M = Model(); M.name = R.project;
  if (!iRoot) return E_INVALIDARG;
  Walk(iRoot, R, M, log, 0);
  int k[4] = { 0, 0, 0, 0 }; for (auto &it : M.items) k[it.kind]++;
  log.Info("extracted: pipes " + std::to_string(k[0]) + ", parts " + std::to_string(k[1]) + ", supports " + std::to_string(k[2]) + ", equipment " + std::to_string(k[3]));
  int noLine = 0; for (auto &it : M.items) if (it.kind == K_PIPE && !it.attr.count("LINE") && !it.attr.count("SYSTEM")) ++noLine;
  if (noLine) log.Warn(std::to_string(noLine) + " pipes without line attributes — check [AttrMap] names");
  return M.items.empty() ? S_FALSE : S_OK;
}

HRESULT HWOPidExtractor::ReadSrsGrid(const Rule &R, Grid &G, HWOPidLog &log)
{
  G = Grid();
  if (!R.grid.fromSrs) return S_FALSE;
  CATISrsUseCoordinateConverter *cv = NULL;
  if (FAILED(CATSrsUseInstantiateService::CreateSrsCoordinateConverter(cv)) || !cv) { log.Warn("SRS converter not available — only Plane= lines of the rule are used"); return S_FALSE; }   // [C]
  const char ax[3] = { 'X', 'Y', 'Z' };
  for (int a = 0; a < 3; ++a) {
    int found = 0; double last = 1e300;
    for (int n = R.grid.from[a]; n <= R.grid.to[a]; ++n) {
      CATLISTV(CATUnicodeString) in;                                          // [C] order CROSS, LONG, DECK ; [E] "<plane name>" with 0 offset
      for (int b = 0; b < 3; ++b) in.Append(CATUnicodeString((R.grid.srsPrefix[b] + std::to_string(b == a ? n : 0)).c_str()));
      CATMathPoint p;
      if (FAILED(cv->ConvertSrsCoordToAbsoluteCoord(in, p))) continue;        // [C]
      double c = a == 0 ? p.GetX() : (a == 1 ? p.GetY() : p.GetZ());
      if (std::fabs(c - last) < 1e-6) continue;
      last = c;
      RefPlane rp; rp.axis = ax[a]; rp.name = R.grid.showPrefix[a] + std::to_string(n); rp.pos = c; G.planes.push_back(rp); ++found;
    }
    log.Info(std::string("SRS axis ") + ax[a] + ": " + std::to_string(found) + " planes");
  }
  cv->Release();
  return S_OK;
}
