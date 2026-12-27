#!/usr/bin/env python3
"""python3 src_mock/build.py SOFTERPAWS_MOCKUP.html PURRREQ_ui.js : shared parts from the sister projects -> docs/mockup/index.html"""
import sys,os
h=os.path.dirname(os.path.abspath(__file__));sp=open(sys.argv[1]).read();eq=open(sys.argv[2]).read();rd=lambda n:open(os.path.join(h,n)).read()
def cut(src,a,b,inc=False): i=src.index(a);j=src.index(b,i);return src[i:j+(len(b) if inc else 0)]
css=cut(sp,'<style>','</style>',True).replace('</style>',rd('extra.css')+'</style>')
logo=open(os.path.join(h,'../packaging/icon/hotpaws.svg')).read().replace('width="512" height="512"','width="40" height="40" aria-label="cat head"')
body=rd('body.html').replace('@@HANDLES@@',cut(sp,'  <div class="hd n"','  <div class="cheek l"')).replace('@@LOGO@@',logo).replace('@@PRESETS@@',cut(sp,'     <button class="btn" id="pprev"','    </div>\n    <div class="sp">'))
knobs=cut(eq,"const knobs={};function buildKnobs","@@WOOD@@").replace("const col=i=>COLS[(P.bands[i]?P.bands[i].id-1:i)%8];\n","").replace('<canvas style="width:46px;height:46px"></canvas>','<canvas style="width:${el.classList.contains(\'big\')?84:46}px;height:${el.classList.contains(\'big\')?84:46}px"></canvas>').replace("sz:46}","sz:el.classList.contains('big')?84:46}").replace("GL.includes(id)","GL[id]")
audio=cut(eq,'async function initAudio','@@GEN@@').replace('const code=LinFir.toString()+"\\nconst MODELS="+JSON.stringify(MODELS)+";\\n"+E.toString()','const code=HotStyles.toString()+";const {TYPES,STYLES,isCrush,shapeF,areaF}=HotStyles();const HotEngine="+E.toString()+";"').replace('new PurrEngine(','new HotEngine(').replace("'purrreq'","'hotpaws'")
P=dict(GEN=open(os.path.join(os.path.dirname(sys.argv[2]),'loops.js')).read(),WOOD=cut(sp,'const WALNUT_L','function buildChoices'),TIPS=cut(sp,'/* ---------- tooltips',"$('#pname').onchange"),PRESETJS=cut(sp,'const allKeys','$(\'#pexp\')').replace("f:Default","f:Init"),WINDOW=cut(sp,'/* ---------- window size','/* ---------- start').replace('DH=696','DH=700').replace('DW=1300','DW=1440'),
 FILLP=cut(eq,'function fillPresets','const snap='),UNDO=cut(eq,'/* ---------- undo','/* ---------- engine link'),AUDIO=audio,KNOBS=knobs,SPECTRA=cut(eq,'const spI=new','function msgAt').replace('f/1.0125/df,b0=f*1.0125/df','f/1.0117/df,b0=f*1.0117/df'),METERS=cut(eq,'function meters()','function small(').replace("P.g.auto?'auto '+(mt.mk<0?'':'+')+mt.mk.toFixed(1)+' dB':'auto off'","P.g.match?'auto gain on':'auto gain off'").replace('P.g.auto?','P.g.match?').replace('Under them what Auto gain does. ',''),SETDLG=cut(eq,"$('#bset').onclick","$('#babout')"),RIG=cut(eq,'async function togglePlay','document.addEventListener'))
js=rd('ui.js')
for k,v in P.items():
    assert '@@'+k+'@@' in js,k; js=js.replace('@@'+k+'@@',v)
out='<!DOCTYPE html>\n<html lang="en" data-look="b"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">\n<title>Hot Paws Saturator mockup</title>\n'+css+'</head>\n<body>\n'+body+'<script>\n'+rd('styles.js')+rd('engine.js')+'</script>\n<script>\n'+js+'</script>\n</body></html>\n'
open(os.path.join(h,'../docs/mockup/index.html'),'w').write(out);print(len(out))
