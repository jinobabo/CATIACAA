# step specs: (uc, run, view, dw, side, dlg, cam, opt)
def S(uc,run=1,view='3d',dw=None,side='rep',dlg=1,cam=None,opt=None,extra=None):
    return dict(uc='OUT-'+str(uc),run=run,view=view,dw=dw,side=side,dlg=dlg,cam=cam,opt=opt,extra=extra)
SPEC={
'OUT-078':[S('078',0,side='fitgap'),S('078'),S('078',dlg=0,side='log'),S(117,0),S(117)],
'OUT-109':[S(109,0,cam='top',side='fitgap'),S(109,0,'2d','plan'),S(109),S(109,dlg=0,cam='iso'),S(109,view='2d',dw='plan',side='log')],
'OUT-110':[S(110,0,cam='top',dlg=0,side='fitgap'),S(110,0),S(110),S(110,view='2d',dw='plan'),S(110,view='2d',dw='plan',side='log',extra='spOn')],
'OUT-111':[S(111,0,cam='top',dlg=0,side='fitgap'),S(111,0),S(111),S(111,opt='xray'),S(111,view='2d',dw='plan'),S(111,dlg=0,side='log',view='2d',dw='plan')],
'OUT-113':[S(113,0),S(113,0,dlg=0,cam='top'),S(113,0,'2d','plan'),S(113,view='2d',dw='plan'),S(113,view='2d',dw='plan',side='log',extra='y_back')],
'OUT-114':[S(114,0,'2d','plan',side='fitgap'),S(114,view='2d',dw='plan'),S(114,view='2d',dw='plan',dlg=0),S(114,view='2d',dw='plan',side='log'),S(114,view='2d',dw='plan',dlg=0,side='fitgap'),S(114,view='2d',dw='plan',side='rep')],
'OUT-115':[S(115,0,side='fitgap'),S(115,0),S(115),S(115,view='2d',dw='mast'),S(115,view='2d',dw='mast',dlg=0,side='log')],
'OUT-116':[S(116,0,cam='top',dlg=0),S(116,0),S(116),S(116,view='2d',dw='plan',side='log')],
'OUT-117':[S(117,0,side='fitgap'),S(117,0),S(117,0,cam='iso'),S(117),S(117,dlg=0,side='log')],
'OUT-118':[S(118,0,dlg=0,side='fitgap'),S(118,0),S(118,0,'2d','front'),S(118),S(118,view='2d',dw='front',side='log')],
'OUT-119':[S(119,0),S(119,0,side='fitgap'),S(119),S(119,opt='xray'),S(119,view='2d',dw='plan',side='log')],
'OUT-120':[S(120,0),S(120,0,side='fitgap'),S(120,0,cam='top',dlg=0),S(120),S(120,dlg=0,side='log')],
'OUT-121':[S(121,0,side='fitgap'),S(121,0),S(121),S(121,dlg=0,cam='top'),S(121,view='2d',dw='plan',side='log')],
'OUT-122':[S(122,0),S(122,0,side='fitgap'),S(122),S(122,opt='xray',side='log')],
'OUT-123':[S(123,0,side='fitgap'),S(123,0),S(123),S(123,dlg=0,cam='iso'),S(123,side='log')],
'OUT-124':[S(124,0),S(124,0,cam='top',dlg=0,side='fitgap'),S(124),S(124,side='log')],
'OUT-125':[S(125,0),S(125,0,side='fitgap'),S(125),S(125,dlg=0,side='log')],
'OUT-126':[S(126,0,cam='top',dlg=0,side='fitgap'),S(126,0),S(126),S(126,side='log'),S(126,view='2d',dw='plan')],
'OUT-127':[S(127,0,dlg=0,side='fitgap'),S(127,0),S(127),S(127,view='2d',dw='side'),S(127,view='2d',dw='plan',side='log')],
}
if __name__=='__main__':
    import json; json.dump(SPEC,open('specs.json','w'),ensure_ascii=False,indent=0)
