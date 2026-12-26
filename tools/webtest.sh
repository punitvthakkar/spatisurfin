#!/bin/bash
# Serves build/web, starts the game in a real browser, saves shots/web_*.png and prints the log and frame rate.
cd "$(dirname "$0")/.."; sed "s#print:t=>console.log(t)#print:t=>{(window._log=window._log||[]).push(t)}#; s#printErr:t=>console.warn(t)#printErr:t=>{(window._log=window._log||[]).push(t)}#" build/web/index.html > build/web/test.html
echo '<script>setInterval(()=>{if(window.Module&&Module._webFps&&Module.HEAPF32)document.title=JSON.stringify({fps:Module._webFps(),heapMB:Module.HEAPF32.length*4>>20,cost:((window._log||[]).filter(l=>/^ms tiles/.test(l)).pop()||"").replace(/.*rdFrame/,"rdFrame"),log:(window._log||[]).filter(l=>!/^ms tiles/.test(l)).slice(0,30)})},500)</script>' >> build/web/test.html
python3 -m http.server 8437 -d build/web >/dev/null 2>&1 & srv=$!
B="camoufoxpersonalcli --session tin --window 1600x800"; $B open http://localhost:8437/test.html >/dev/null 2>&1
for i in $(seq 1 25); do r=$($B eval "document.getElementById('go').textContent" 2>/dev/null); [[ "$r" == *Play* ]] && break; $B wait 700 >/dev/null 2>&1; done; echo "button: $r"
$B eval "document.getElementById('go').click()" >/dev/null 2>&1; $B wait 2500 >/dev/null 2>&1; $B screenshot shots/web_menu.png >/dev/null 2>&1
$B eval "(()=>{const k=(t,c)=>dispatchEvent(new KeyboardEvent(t,{code:c}));k('keydown','Escape');k('keyup','Escape');})()" >/dev/null 2>&1; $B wait 1200 >/dev/null 2>&1; $B eval "(()=>{const c=document.getElementById('canvas'),t=(x,y)=>{for(const e of['mousedown','mouseup'])c.dispatchEvent(new MouseEvent(e,{clientX:innerWidth*x,clientY:innerHeight*y,bubbles:true}))};t(.42,.47);setTimeout(()=>t(.42,.15),900)})()" >/dev/null 2>&1; $B wait 6000 >/dev/null 2>&1; $B screenshot shots/web_play.png >/dev/null 2>&1
$B title
$B close >/dev/null 2>&1; kill $srv; rm -f build/web/test.html
for f in menu play; do [ -f shots/web_$f.png ] && sips -s format jpeg -Z 1400 shots/web_$f.png --out shots/web_$f.jpg >/dev/null 2>&1 && rm shots/web_$f.png; done
