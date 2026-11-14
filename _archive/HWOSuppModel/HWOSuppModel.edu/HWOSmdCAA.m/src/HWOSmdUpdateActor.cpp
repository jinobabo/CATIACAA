// HWOSmdUpdateActor.cpp (OUT-224 v01) — see header
#include "HWOSmdUpdateActor.h"
#include "HWOSmdCatia.h"
#include "CATIAlias.h"
#include "CATIPLMNavOccurrence.h"
#include "CATIPLMNavInstance.h"
#include "CATIPLMNavEntity.h"
#include "CATListOfInt.h"

using namespace HWOSMD;
CATImplementClass(HWOSmdUpdateActor, DataExtension, CATPLMUpdateActorADP, HWO_SUPP);   // [E] late type = HWO SUPP PLM type name

HWOSmdUpdateActor::HWOSmdUpdateActor() {}
HWOSmdUpdateActor::~HWOSmdUpdateActor() {}

std::string HWOSmdUpdateActor::SupportName()
{
  CATIAlias_var al = this;                                                    // [E] support reference title = support name
  return !al ? std::string() : std::string(al->GetAlias().ConvertToChar());
}

static bool LoadOne(HWOSmdContext &ctx, const std::string &name, Support &s, std::vector<Run> &runs, HWOSmdLog &log)
{
  if (FAILED(HWOSmdCatia::Init(ctx, log))) return false;
  std::vector<Support> all; HWOSmdCatia::LoadSupports(ctx, all, log);
  for (auto &x : all) if (x.name == name) { s = x; HWOSmdCatia::ReadRuns(ctx, runs, log); return true; }
  return false;
}

HRESULT HWOSmdUpdateActor::GetInDependencies(CATListValCATBaseUnknown_var &oDep, CATListOfInt &oMode)
{
  // the related runs: occurrences of the root whose PLM_ExternalID is in the relate records → their references  [D]
  HWOSmdContext ctx; HWOSmdLog log; Support s; std::vector<Run> runs;
  if (!LoadOne(ctx, SupportName(), s, runs, log)) return S_OK;
  CATListPtrCATIPLMNavOccurrence kids; std::vector<CATIPLMNavOccurrence *> stack;
  CATIPLMNavOccurrence *root = (CATIPLMNavOccurrence *)ctx.spRoot; if (!root) return S_OK;
  root->AddRef(); stack.push_back(root);
  while (!stack.empty()) {
    CATIPLMNavOccurrence *o = stack.back(); stack.pop_back();
    CATIPLMNavInstance *inst = NULL;
    if (SUCCEEDED(o->GetRelatedInstance(inst)) && inst) {
      CATIPLMNavEntity *ent = NULL;
      if (SUCCEEDED(inst->QueryInterface(IID_CATIPLMNavEntity, (void **)&ent)) && ent) {
        CATListOfCATUnicodeString pn, pv; ent->GetPublicAttributes(pn, pv); ent->Release();
        for (int i = 1; i <= pn.Size() && i <= pv.Size(); ++i) if (std::string(pn[i].ConvertToChar()) == "PLM_ExternalID")
          for (auto &rl : s.rel) if (rl.runId == pv[i].ConvertToChar()) {
            CATIPLMNavReference *ref = NULL;
            if (SUCCEEDED(o->GetRelatedReference(ref)) && ref) { oDep.Append(CATBaseUnknown_var(ref)); oMode.Append(3); ref->Release(); }   // [C] EditMode = 3
          }
      }
      inst->Release();
    }
    CATListPtrCATIPLMNavOccurrence ch;
    if (SUCCEEDED(o->ListChildren(ch))) for (int i = 1; i <= ch.Size(); ++i) if (ch[i]) stack.push_back(ch[i]);
    o->Release();
  }
  return S_OK;
}

HRESULT HWOSmdUpdateActor::GetUnitStatus(CATPLMUpdateStatus &oStatus)
{
  HWOSmdContext ctx; HWOSmdLog log; Support s; std::vector<Run> runs;
  if (!LoadOne(ctx, SupportName(), s, runs, log)) { oStatus = Status_UpToDate; return S_OK; }
  oStatus = NeedsFollow(s, runs) ? Status_OutOfDate : (s.status == ST_RIGID_RULE_WARN ? Status_UpToDateWithWarnings : Status_UpToDate);
  return S_OK;
}

HRESULT HWOSmdUpdateActor::UnitPLMUpdate(CATUnicodeString &oErr)
{
  HWOSmdContext ctx; HWOSmdLog log; Support s; std::vector<Run> runs;
  if (!LoadOne(ctx, SupportName(), s, runs, log)) { oErr = "HWO support data not found"; return E_FAIL; }
  Result r = Follow(ctx.book, s, runs, ctx.settings);
  if (!r.ok) { oErr = CATUnicodeString(r.msgs.empty() ? "follow failed" : r.msgs[0].c_str()); return E_FAIL; }
  if (r.sup.status == ST_ORPHAN) { oErr = CATUnicodeString((s.name + ": all related pipes / trays deleted").c_str()); return E_FAIL; }
  if (FAILED(HWOSmdCatia::Apply(ctx, r.sup, log))) { oErr = CATUnicodeString(log.text.c_str()); return E_FAIL; }
  return S_OK;
}

HRESULT HWOSmdUpdateActor::GetVisibility(ActorVisibility &oV) { oV = AlwaysVisible; return S_OK; }
