const sharp=require("sharp"),fs=require("fs");
(async()=>{
 process.chdir(__dirname+'/board');
 const frames=[];
 for(let i=1;i<=39;i++){
  const raw=fs.readFileSync('page'+i+'.raw'),rgb=Buffer.alloc(360*360*3);
  for(let j=0;j<360*360;j++){
   const v=raw.readUInt16LE(2*j);
   rgb[3*j]=(v>>11)*255/31;rgb[3*j+1]=((v>>5)&63)*255/63;rgb[3*j+2]=(v&31)*255/31;
  }
  const input=await sharp(rgb,{raw:{width:360,height:360,channels:3}}).png().toBuffer();
  frames.push(input);fs.writeFileSync('page'+i+'.png',input);
 }
 async function poster(ids,cols,file){
   await sharp({create:{width:cols*380,height:Math.ceil(ids.length/cols)*380,channels:3,background:'#111111'}})
   .composite(ids.map((n,j)=>({input:frames[n-1],left:10+380*(j%cols),top:10+380*Math.floor(j/cols)}))).png().toFile(file+'.png');
 }
 await poster([35,36,37],3,"imu-pitch");
 await poster([8,7,39,9,38,5],3,"imu-status");
 await poster([26,27,28,29,30,31],3,"vent-tests");
 await poster([32,33,34],3,"vent-speed");
 await poster([26,27],2,"vent-preview");
 await poster([1,2,3,4,5,6,7,12],4,"kaifeng");
 await poster([3,4,19,23,21,24],2,"actions");
 await poster([10,11,9,13,14,15,16,17,18],3,"unbound");
})().catch(e=>{console.error(e);process.exitCode=1})
