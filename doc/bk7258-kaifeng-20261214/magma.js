// All playback modes advance this same column. Speed can jump, magma cannot.
function pressureFor(speed,limit,latched=false){
 if(speed==null||speed<=0)return 0;
 const ratio=speed/limit;
 if(speed>=limit||latched)
  return 1.08+.27*clamp((speed-limit)/Math.min(28,160-limit));
 return .98*ratio
}
function advanceMagma(sim,speed,limit,dt){
 if(speed==null){sim.level=0;sim.latched=false;sim.trail=[];return}
 sim.latched=speed>=limit||(sim.latched&&speed>limit-4);
 const goal=pressureFor(speed,limit,sim.latched),diff=goal-sim.level;
 const rate=diff>=0?.38:.46;
 sim.level+=Math.sign(diff)*Math.min(rate*dt,Math.abs(diff)*(1-Math.exp(-dt*9)));
 if(Math.abs(goal-sim.level)<.0001)sim.level=goal
 // Timestamp history lets every ejected droplet keep its launch speed.
 sim.clock=(sim.clock||0)+dt;
 const a=sim.trail??=[];
 a.push([sim.clock,sim.level]);
 while(a.length>2 && a[1][0]<sim.clock-3.5)a.shift();
}
function stage(level){
 if(level<.13)return '静默';
 if(level<.38)return '山腹微亮';
 if(level<.83)return '沿裂隙上升';
 if(level<1)return '逼近山口';
 return '向外喷发'
}
