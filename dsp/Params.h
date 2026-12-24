#pragma once
enum TealParam { pVoice,pGain,pBass,pMid,pTreble,pPresence,pDepth,pGate,pMaster,pPedalOn,pPedal,pDrive,pCabA,pCabB,pBlend,
    pLowCutA,pHighCutA,pDistA,pPanA,pLowCutB,pHighCutB,pDistB,pPanB,pAlign,pTrem,pRate,pChorus,pRepeats,pDelay,pTime,pReverb,pSize,
    pInTrim,pOutTrim,pBypass,pInMeter,pOutMeter,pCount };
enum { kNumVoices=6, kNumPedals=3 };
static const char*const kVoiceNames[kNumVoices]={"CLEAN","CHIME","CRUNCH","LEAD","DOOM","DEATH"};
static const char*const kPedalNames[kNumPedals]={"TIGHT","FUZZ","SAW"};
struct ParamInfo{ const char*name,*sym; float def,min,max; };
static const ParamInfo kParams[pCount]={
 {"Voice","voice",2,0,5},{"Gain","gain",5,0,10},{"Bass","bass",5,0,10},{"Middle","mid",5,0,10},{"Treble","treble",5,0,10},{"Presence","presence",5,0,10},{"Depth","depth",5,0,10},{"Gate","gate",0,0,10},{"Master","master",5,0,10},
 {"Pedal On","pedalon",0,0,1},{"Pedal","pedal",0,0,2},{"Drive","drive",5,0,10},{"Cab A","caba",15,0,139},{"Cab B","cabb",9,0,139},{"Blend","blend",0,0,10},
 {"Low Cut A","lowcuta",0,0,10},{"High Cut A","highcuta",10,0,10},{"Distance A","dista",0,0,10},{"Pan A","pana",5,0,10},{"Low Cut B","lowcutb",0,0,10},{"High Cut B","highcutb",10,0,10},{"Distance B","distb",0,0,10},{"Pan B","panb",5,0,10},{"Auto Align","align",1,0,1},
 {"Tremolo","trem",0,0,10},{"Trem Rate","rate",5,0,10},{"Chorus","chorus",0,0,10},{"Repeats","repeats",3,0,10},{"Delay","delay",0,0,10},{"Delay Time","time",5,0,10},{"Reverb","reverb",0,0,10},{"Reverb Size","size",5,0,10},
 {"Input Trim","intrim",0,-24,24},{"Output Trim","outtrim",0,-24,24},{"Bypass","bypass",0,0,1},{"Input Level","inlevel",0,0,4},{"Output Level","outlevel",0,0,4}};
