let engine;
const $=id=>document.getElementById(id);
function seedToBigInt(raw){
  const s=raw.trim();
  if(!/^[+-]?\d+$/.test(s)) throw new Error("Enter a numeric Minecraft seed.");
  return BigInt.asUintN(64,BigInt(s));
}
async function loadEngine(){
  if(!engine) engine=await FortressModule({locateFile:f=>f});
  return engine;
}
function render(data){
  const root=$("results"); root.innerHTML="";
  if(!data.fortresses.length){root.innerHTML='<p>No fortresses found in that radius. Try a larger radius.</p>';return;}
  data.fortresses.sort((a,b)=>b.score-a.score);
  data.fortresses.forEach((f,i)=>{
    const el=document.createElement("article");el.className="card";
    const tags=[["pieces",f.pieces],["bridges",f.bridges],["corridors",f.corridors],["crossings",f.crossings],["spawner bridges",f.spawners],["wart corridors",f.wart]];
    el.innerHTML='<div class="muted">RANK #'+(i+1)+'</div><div class="score">'+f.score.toFixed(1)+'</div><div class="coords">X '+f.x+' · Z '+f.z+'</div><div>'+tags.map(([k,v])=>'<span class="pill">'+k+': '+v+'</span>').join("")+'</div><div class="muted" style="margin-top:8px">Approx. footprint '+f.width+' × '+f.depth+' blocks</div><div class="layout"><canvas width="320" height="220"></canvas></div>';
    root.appendChild(el); draw(el.querySelector("canvas"),f.layout);
  });
}
function draw(canvas,pieces){
  const ctx=canvas.getContext("2d");ctx.fillStyle="#101812";ctx.fillRect(0,0,320,220);
  if(!pieces.length)return;
  let minx=Math.min(...pieces.map(p=>p.x0)),maxx=Math.max(...pieces.map(p=>p.x1)),minz=Math.min(...pieces.map(p=>p.z0)),maxz=Math.max(...pieces.map(p=>p.z1));
  const scale=Math.min(280/Math.max(1,maxx-minx+1),180/Math.max(1,maxz-minz+1));
  for(const p of pieces){const x=20+(p.x0-minx)*scale,z=20+(p.z0-minz)*scale,w=Math.max(2,(p.x1-p.x0+1)*scale),h=Math.max(2,(p.z1-p.z0+1)*scale);
    ctx.fillStyle=p.type.includes("crossing")||p.type.includes("Crossing")?"#c9a46d":p.type.includes("Corridor")?"#85b77b":"#6b91a0";ctx.fillRect(x,z,w,h);}
}
$("scan").addEventListener("click",async()=>{
  const btn=$("scan"),status=$("status");btn.disabled=true;$("results").innerHTML="";
  try{
    const seed=seedToBigInt($("seed").value),radius=Number($("radius").value);
    if(!Number.isFinite(radius)||radius<1000||radius>2000000)throw new Error("Radius must be between 1,000 and 2,000,000 Nether blocks.");
    status.textContent="Loading world-generation engine…";
    const mod=await loadEngine();status.textContent="Scanning fortress regions and generating piece layouts…";
    const seedLo=Number(seed & 0xffffffffn), seedHi=Number((seed >> 32n) & 0xffffffffn);
    const n=mod._scanFortresses(seedLo,seedHi,Math.trunc(radius));
    const ptr=mod._getResultPtr(),len=mod._getResultLen();
    const bytes=new Uint8Array(len);
    for(let i=0;i<len;i++) bytes[i]=mod._getResultByte(i);
    const raw=new TextDecoder().decode(bytes);
    const data=JSON.parse(raw);render(data);
    status.textContent="Finished. Found "+data.fortresses.length+" fortress(es) within "+radius.toLocaleString()+" Nether blocks.";
  }catch(e){status.textContent=e.message||String(e);status.className="status error";}
  finally{btn.disabled=false;}
});
