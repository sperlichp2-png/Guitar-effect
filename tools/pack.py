# Zabalí volně šiřitelné modely (GPL v3) do assets/amp a připraví katalog.
#   python3 tools/pack.py <složka s repozitáři NAM_models a ToneLibrary> <program /tmp/probe>
import json,sys,struct,os,re,glob,subprocess,numpy as np
S=sys.argv[1]; PROBE=sys.argv[2]; D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../app/src/main/assets/')
N=S+'/NAM_models/'; T=S+'/ToneLibrary/'
R=[] # (soubor, název, druh, skupina, knoflík)
def a(f,n,g,k='amp',knob=None): R.append((f,n,k,g,knob))
nam=lambda s:N+s+'.nam'
# --- Fender / americké čisté
a(nam('Tim R Fender TwinVerb Norm Bright'),'Fender Twin – Normal','Fender a čisté'); a(nam('Tim R Fender TwinVerb Vibrato Bright'),'Fender Twin – Vibrato','Fender a čisté')
for f,n in [('FenderPrinceton_clean','Fender Princeton – čistý'),('FenderPrinceton_highLevel','Fender Princeton – naplno'),('BluesJR-FullD','Fender Blues Junior – naplno')]: a(T+'NeuralPi/'+f+'.json',n,'Fender a čisté')
for k in (.3,.6,.9): a(T+'Proteus/BluesJrAmp_VolKnob.json',f'Fender Blues Junior – volume {k*10:.0f}','Fender a čisté',knob=k)
a(T+'Proteus/PrincetonAmp_Clean.json','Fender Princeton II – čistý','Fender a čisté')
# --- Vox / britské čisté
a(nam('Phillipe P VOXAC15-TopBoost'),'Vox AC15 – Top Boost','Vox a Matchless')
for i in (1,2,3): a(nam(f'Phillipe P VOXAC15-JonAr{i}'),f'Vox AC15 – nastavení {i}','Vox a Matchless')
a(T+'Proteus/MatchlessSC30_Ch1_DirectOut.json','Matchless SC30','Vox a Matchless')
# --- Marshall
for f,n in [('JCM2000 Clean','JCM2000 – čistý'),('JCM2000 Crunch','JCM2000 – crunch'),("JCM2000 Crunch 805'd",'JCM2000 – crunch + booster'),('JCM2000 L2 G6','JCM2000 – lead'),("JCM2000 L2 G6 805'd",'JCM2000 – lead + booster'),('JCM2000 L2 G8','JCM2000 – lead naplno'),("JCM2000 L2 G8 805'd",'JCM2000 – lead naplno + booster')]: a(nam('Tim R '+f),'Marshall '+n,'Marshall')
for f,n in [('ChAG4','A4'),('CHAG6','A6'),('ChAG8','A8'),('chAG10','A10'),('ChBG8','B8'),('ChBG12','B12'),('ChBG16','B16'),('ChBG20','B20')]: a(nam('Tim R JCM90050WDualVerb'+f),f'Marshall JCM900 – kanál {n[0]}, gain {n[1:]}','Marshall')
for f,n in [('CL-GR-NoDrive-ESR0,005','čistý'),('CR-OR-NoDrive-ESR0,017','crunch'),('CR-OR-SD1-ESR0,018','crunch + SD-1'),('OD1-GR-NoDrive-ESR0,015','OD1'),('OD1-GR-M77-ESR0,018','OD1 + M77'),('OD2-RD-NoDrive-ESR0,003','OD2')]: a(nam('Phillipe P JVM-'+f),'Marshall JVM – '+n,'Marshall')
# --- lampáky ve stylu Plexi
for f,n in [('Ch1 Norm','kanál 1'),('Ch1 Br','kanál 1 bright'),('Ch2 Norm','kanál 2'),('Ch2 Br','kanál 2 bright'),('Bridged BR Bias','propojené kanály'),('Pushed','přibuzený'),('Pushed TS9','přibuzený + TS9'),("Max'd",'naplno'),("Max'd TS9",'naplno + TS9'),('Bridged Kloned','propojené + Klon')]: a(nam('Tim R Magnatone Super 59 Mkii '+f),'Magnatone Super 59 – '+n,'Vintage a Plexi')
for f,n in [('Bridged Blend','směs kanálů'),('Bridged Driven','směs naplno')]: a(nam('Tim R Magnatone Super 59 MKii '+f),'Magnatone Super 59 – '+n,'Vintage a Plexi')
for f,n in [(' MIG50','samotný'),('MIG50 + Klone','+ Klon'),('MIG50 + SparkleDrive','+ Sparkle Drive'),('MIG50 + DOD FX56B','+ DOD FX56'),('MIG50 + ThroneTorcher','+ Throne Torcher')]: a(nam('Mikhail K Sovtek'+f),'Sovtek MIG-50 – '+n,'Vintage a Plexi')
for f,n in [('Lo-AfterBreakUp-ESR0,001','na hraně'),('Lo-CrunchGain-ESR0,024','crunch'),('Hi-MidGain-ESR0,003','střední gain'),('Hi-HiNoon-ESR0,024','vysoký gain')]: a(nam('Phillipe P LaneyGH100S-'+f),'Laney GH100S – '+n,'Vintage a Plexi')
for k in (.3,.7): a(T+'Proteus/Supro_Bold_DriveKnob.json',f'Supro Bold – drive {k*10:.0f}','Vintage a Plexi',knob=k)
# --- Mesa
for f,n in [('MesaBoogieMk2b_Clean','Mark IIB – čistý'),('MesaBoogieMk2b_Crunch','Mark IIB – crunch'),('MesaBoogieMk2b_highGain','Mark IIB – high gain'),('MesaBoogie_Studio22_Clean','Studio .22 – čistý'),('MesaBoogie_Studio22_highGain','Studio .22 – high gain')]: a(T+'NeuralPi/'+f+'.json','Mesa '+n,'Mesa Boogie')
for k in (.3,.55,.85): a(T+'Proteus/Mesa_IICplus_DriveKnob_DirectOut.json',f'Mesa Mark IIC+ – drive {k*10:.0f}'.replace('6','5.5') if k==.55 else f'Mesa Mark IIC+ – drive {k*10:.0f}','Mesa Boogie',knob=k)
a(T+'Proteus/MesaIICplus_Drive8_5EQoff.json','Mesa Mark IIC+ – bez EQ','Mesa Boogie'); a(nam('Roman A LT_MESA_MARKIV_1'),'Mesa Mark IV','Mesa Boogie')
for k in (.3,.7): a(T+'Proteus/Mooer_CaliMkIV_GainKnob.json',f'Cali Mark IV (Mooer) – gain {k*10:.0f}','Mesa Boogie',knob=k)
a(T+'Proteus/MesaMiniRec_HighGain_DirectOut.json','Mesa Mini Rectifier','Mesa Boogie')
# --- 5150 rodina
for f,n in [('5150 BlockLetter - NoBoost','5150 Block Letter'),('5150 BlockLetter - Boosted','5150 Block Letter + booster'),('6505+ Green ch - NoBoost','6505+ zelený'),('6505+ Red ch - NoBoost','6505+ červený'),('6505+ Red Ch - NoBoost rock','6505+ červený rock'),('6505+ Red ch - MXR Drive','6505+ červený + MXR'),('6534+ No Boost','6534+'),('6534+ OD808','6534+ + OD808'),('6534+ MXR M77','6534+ + M77'),('JSX-Crunch-NoBoost-0,004','JSX – crunch'),('JSX-Crunch-OD808-ESR0,007','JSX – crunch + OD808'),('JSX Ultra - No Boost','JSX – ultra'),('JSX Ultra - OD808','JSX – ultra + OD808'),('XXX-KT77-NoBoost','XXX'),('XXX-KT77-OD808','XXX + OD808'),('XXX-6L6-Wendigo-ESR0,016','XXX + Wendigo')]: a(nam('Helga B '+f),'Peavey '+n,'Peavey a EVH')
for f,n in [('III Blue - NoBoost','modrý'),('III Blue - M77 Boost','modrý + M77'),('III Red - NoBoost','červený'),('III Red - 805 Boost','červený + 805'),('III Red - NoBoostBALLS','červený se spodkem')]: a(nam('Helga B '+f),'EVH 5150 III – '+n,'Peavey a EVH')
for f,n in [('Clean ish','skoro čistý'),('Crunch No Boost','crunch'),('Crunch + TS9','crunch + TS9'),('Lead No Boost','lead'),('Lead + TS9','lead + TS9')]: a(nam('Tim R 5152 '+f),'EVH 5152 – '+n,'Peavey a EVH')
for f,n in [('Bug333-Clean-ESR0,002','Bugera 333 – čistý'),('Bug333-Crunch-NoDrive-ESR0,002','Bugera 333 – crunch'),('Bug1990-Lead-NoDrive-ESR0,004','Bugera 1990 – lead'),('Bugera6262-Crunch-NoDrive-ESR0,002','Bugera 6262 – crunch'),('Bugera6262-Lead-NoDrive-ESR0,009','Bugera 6262 – lead'),('Bugera6262-Lead-M77-ESR0,020','Bugera 6262 – lead + M77')]: a(nam('Phillipe P '+f),n,'Peavey a EVH')
# --- moderní high gain
for f,n in [('KSR CERES - light blue channel - all noon EQ','KSR Ceres – modrý'),('KSR CERES - purple channel - all noon EQ','KSR Ceres – fialový'),('KSR VESTA - light blue channel - all noon EQ','KSR Vesta – modrý'),('KSR VESTA - purple channel - all noon EQ','KSR Vesta – fialový')]: a(nam('Jason Z '+f),n,'Moderní high gain')
for f,n in [('Tudor N Driftwood Nightmare Low Gain','Driftwood Nightmare'),('Tudor N Driftwood Nightmare Low Gain   TS','Driftwood Nightmare + TS'),('Tudor N Driftwood Nightmare High Gain   HM2','Driftwood Nightmare + HM-2'),('Tudor N Ceriatone Molecular 50','Ceriatone Molecular 50'),('Luis R driftwood purple nightmare TS engaged','Driftwood Purple Nightmare'),('Roman A YERASOV_MESHUGGAH','Yerasov 5000'),('Roman A YERASOV_MESHUGGAH_BOOSTED','Yerasov 5000 + booster'),('Tom C Axe FX 2 Engl Savage','Engl Savage (Axe-Fx)'),('Tom C Axe FX 2 Orange Rockerverb','Orange Rockerverb (Axe-Fx)'),('Tom C Engl e530 preamp & 840 power amp with Boss DS1 Overdrive','Engl E530 + DS-1')]: a(nam(f),n,'Moderní high gain')
for g in (2,4,5,6): a(nam(f'Tim R Jet City G{g}'),f'Jet City (Soldano) – gain {g}','Soldano, Splawn, Friedman')
a(nam('Tim R Jet City G9 Boosted'),'Jet City (Soldano) – gain 9 + booster','Soldano, Splawn, Friedman')
for f,n in [('Soldano_crunch','Soldano – crunch'),('Soldano_highGain','Soldano – high gain')]: a(T+'NeuralPi/'+f+'.json',n,'Soldano, Splawn, Friedman')
for g in (1,2,3): a(nam(f'Tim R Splawn Pro Mod G10 Gear {g}'),f'Splawn Pro Mod – převod {g}','Soldano, Splawn, Friedman'); a(nam(f'Tim R Splawn Pro Mod G10 Gear {g} OD2'),f'Splawn Pro Mod – převod {g}, OD2','Soldano, Splawn, Friedman')
for f,n in [('Clean_B1_M6_T7_MV10_G4','čistý'),('lowGain_MV10_G3.5_klonboost','na hraně + Klon'),('lowDrive_G6_GainStrucLow','nízký drive'),('crunch_G6','crunch'),('crunch_G8','crunch 8')]: a(nam('Sascha S DirtyShirleyMini_'+f),'Friedman Dirty Shirley – '+n,'Soldano, Splawn, Friedman')
a(nam('Sascha S DirtyShirleyCrunch_G4_BuxBoostTight'),'Friedman Dirty Shirley + Bux','Soldano, Splawn, Friedman')
for k in (.3,.6,.9): a(T+'Proteus/FriedmanSmallBox_GainKnob.json',f'Friedman Small Box – gain {k*10:.0f}','Soldano, Splawn, Friedman',knob=k); a(T+'Proteus/Bogner_EcstasyBlue_GainKnob.json',f'Bogner Ecstasy Blue – gain {k*10:.0f}','Boutique',knob=k); a(T+'Proteus/RevvG4_Red_DriveKnob.json',f'Revv G4 – drive {k*10:.0f}','Moderní high gain',knob=k); a(T+'Proteus/Victory_CountessOD_GainKnob.json',f'Victory Countess – gain {k*10:.0f}','Boutique',knob=k)
# --- Dumble a boutique
K='George B Ceriatone King Kong '
for f,n in [('Channel 1 60s mode','kanál 1, šedesátky'),(' chan2 60s br sw2 L','kanál 2, šedesátky'),('chan2 70s both br sw L','kanál 2, sedmdesátky'),('Channel 2 80s mode both br sw R','kanál 2, osmdesátky'),(' KK Ch2 60s solo 80s','sólo')]: a(nam(K+f),'Ceriatone King Kong – '+n,'Boutique')
a(nam('George B V4 Countess 300eps'),'Victory V4 Countess','Boutique')
for f,n in [('DumbleClone_clean','čistý'),('DumbleClone_medGain','střední gain'),('DumbleClone_highGain','high gain')]: a(T+'NeuralPi/'+f+'.json','Dumble (kopie) – '+n,'Boutique')
for k in (.3,.7): a(T+'Proteus/EthosLeadChan_GainKnob.json',f'Ethos Lead – gain {k*10:.0f}','Boutique',knob=k)
a(T+'Proteus/BlackstarHT40_AmpClean.json','Blackstar HT-40 – čistý','Boutique'); a(T+'Proteus/BlackstarHT40_AmpHighGain.json','Blackstar HT-40 – high gain','Boutique')
for f,n in [('RockmanXPR_Clean','Rockman XPR – čistý'),('RockmanXPR_Distortion','Rockman XPR – distortion'),('Rockman_Ultimatum_highGain','Rockman Ultimatum'),('Rockman_Acoustic','Rockman Acoustic')]: a(T+'NeuralPi/'+f+'.json',n,'Rockman')
# --- celé aparáty včetně bedny a mikrofonu
for f,n in [('Bug333-Clean-Cab-ESR0,007','Bugera 333 čistý'),('Bug333-Crunch-NoDrive-Cab-ESR0,005','Bugera 333 crunch'),('Bug333-Lead-NoDrive-Cab-ESR0,007','Bugera 333 lead'),('Bug1990-Lead-NoDrive-Cab-ESR0,011','Bugera 1990 lead'),('Bug6262-Crunch-NoDrive-Cab-ESR0,004','Bugera 6262 crunch'),('Bugera6262-Lead-NoDrive-Cab-ESR0,009','Bugera 6262 lead'),('JVM-CL-GR-NoDrive-Cab-ESR0,007','Marshall JVM čistý'),('JVM-OD2-RD-NoDrive-Cab-ESR0,006','Marshall JVM OD2')]: a(nam('Phillipe P '+f),n+' s bednou','Celé aparáty s bednou','full')
for k in (.3,.7): a(T+'Proteus/BlackstarHT40_GainKnob_SM57mic.json',f'Blackstar HT-40 + SM57 – gain {k*10:.0f}','Celé aparáty s bednou','full',k)
# --- krabičky
P='Krabičky'
for f,n in [('Phillipe P BOSS-SD1-Feather-ESR0,001','Boss SD-1'),('Phillipe P Maxon-OD808-Feather-ESR0,001','Maxon OD808'),('Phillipe P MXR-M77-Feather-ESR0,001','MXR M77'),('Phillipe P Precision-Drive-Feather-ESR0,001','Horizon Precision Drive'),('Phillipe P Dirty Tree-Feather-ESR0,001','Dirty Tree'),('Tim R TS9','Ibanez TS9'),('Tim R TS9 Driven','Ibanez TS9 – víc gainu'),('Tudor N Ibanez Tube Screamer Mini Tone@5_Level@5_Overdrive@5 ESR_0.0005_lite','Tube Screamer Mini'),('Tudor N Ibanez Tube Screamer Mini Tone@8_Level@8_Overdrive@0 ESR_0.0004_lite','Tube Screamer Mini – boost'),('Tim R Seymour Duncan 805','Seymour Duncan 805'),('Tudor N Fortin Grind Mini Knob @ 5 ESR_0.0012_lite','Fortin Grind'),('Tudor N Demonfx Dual Boost - Fortin 33 side Knob@5 ESR_0.0017_lite','Fortin 33'),('Tudor N Demonfx Dual Boost - Xotic EP boost side Knob@5_SW1@up_SW2@up ESR_0.0023_lite','EP Booster'),('Keith B klone_g6_t6_o5','Klon Centaur (kopie)'),('Keith B klone_maxG_t6_o5','Klon Centaur (kopie) – naplno'),('Keith B Klone_plus_BB_lowgain','Klon + Bluesbreaker'),('Keith B Klone_plus_BB_highGain','Klon + Bluesbreaker – víc'),('Keith B PlumesClone_maxG_t5_switch1','Plumes 1'),('Keith B PlumesClone_maxG_t5_switch3','Plumes 3'),('Keith B DS1_g6_t5','Boss DS-1'),('Keith B DS1_maxg_t5','Boss DS-1 – naplno'),('Helga B Boss OS-2','Boss OS-2'),('Helga B PP Rot Mid Boost','PepperPedals Rot – středy'),('Helga B PP Rot Mid Scoop','PepperPedals Rot – vykousnutý'),('Helga B PP Wendigo','PepperPedals Wendigo'),('Peter N HM-2_SWEDE_Lite_ESR-0.0057','Boss HM-2 – švédský'),('Peter N HM-2_V5_L10_H8_D2_Lite_ESR-0.0014','Boss HM-2 – mírnější'),('Jason Z Boss HM2EQ light distortion with dimed EQ knobs use before an amp','Boss HM-2 – jako booster'),('Jason Z Soldano - Super Lead Overdrive pedal nice crunchy rhythm tone','Soldano SLO pedal'),('Jason Z Line 6 UBERMETAL INSANE droom metal at its best','Line 6 Über Metal'),('Jason Z Tech21 dUg DP3X bass preamp pedal all dimed no shift','Tech 21 dUg (basa)')]: a(nam(f),n,P,'pedal')
for f,n in [('BossMetalZoneMt2_highGain','Boss Metal Zone'),('LittleBigMuff','Little Big Muff'),('MIAudio_Crunchbox_midGain','Crunch Box'),('MIAudio_Crunchbox_highGain','Crunch Box – naplno'),('ProCoRat','ProCo RAT'),('WamplerTumnus_highGain','Wampler Tumnus'),('XoticCompSP','Xotic SP Compressor'),('Goat_DistortionGen_lowDist','Goat Generator'),('Goat_DistortionGen_highDist','Goat Generator – naplno'),('PAiA_AxeGrinder_highDist','PAiA Axe Grinder'),('EH_CockFight_highDrive','EHX Cock Fight')]: a(T+'NeuralPi/'+f+'.json',n,P,'pedal')
for f,n,ks in [('MXR78_pedal_DistKnob','MXR 78 Distortion',(.3,.8)),('XoticBB_pedal_GainKnob','Xotic BB Preamp',(.3,.7)),('ProteinBlue_pedal_DriveKnob','Protein Blue',(.5,)),('ProteinGreen_pedal_DriveKnob','Protein Green',(.5,)),('SweetCream_pedal_GainKnob','Sweet Cream',(.5,)),('Benson_Chimaira_pedal_GainKnob','Benson Chimaira',(.3,.8)),('Barber_GC_GainKnob','Barber Gain Changer',(.5,)),('UA_RubyKC_BoostKnob','UA Ruby (Vox pedál)',(.5,))]:
    for k in ks: a(T+'Proteus/'+f+'.json',n+(f' – {k*10:.0f}' if len(ks)>1 else ''),P,'pedal',k)
a(T+'Proteus/PlexiBreed_JTM_pedal.json','PlexiBreed JTM (Plexi pedál)',P,'pedal'); a(T+'Proteus/DS1_fromVideo.json','Boss DS-1 – z videa',P,'pedal')
# --- modely A2 od TONE3000 (MIT)
W=os.path.join(sys.argv[3],'library/models/')
for f,n,g in [('jcm','Marshall JCM800','Marshall'),('ac10','Vox AC10','Vox a Matchless'),('dumble','Dumble Overdrive Special','Boutique'),('deluxe-a2','Fender Deluxe Reverb','Fender a čisté'),('5153','EVH 5153 + booster','Peavey a EVH'),('jc','Roland JC-120','Fender a čisté'),('ampeg','Ampeg V-2','Vintage a Plexi')]: a(W+f+'.nam',n,g)
def slug(s):
    import unicodedata; s=unicodedata.normalize('NFKD',s).encode('ascii','ignore').decode().lower(); return re.sub('[^a-z0-9]+','-',s).strip('-')
def pack(f,knob):
    m=json.load(open(f))
    if m.get('architecture')=='SlimmableContainer': return json.dumps(m,separators=(',',':')).encode()
    if 'state_dict' in m:
        s=m['state_dict'];md=m['model_data'];H=md['hidden_size'];w=np.array(s['rec.weight_ih_l0'],np.float64);h=np.array(s['rec.weight_hh_l0']);b=np.array(s['rec.bias_ih_l0'])+np.array(s['rec.bias_hh_l0'])
        if md['input_size']>1: assert knob is not None,f; b=b+w[:,1]*knob
        W=np.concatenate([np.concatenate([w[:,:1],h],1).ravel(),b,np.zeros(2*H),np.ravel(s['lin.weight']),np.ravel(s['lin.bias'])]); head={'version':'0.5.0','architecture':'LSTM','config':{'num_layers':1,'input_size':1,'hidden_size':H},'sample_rate':48000,'skip':bool(md.get('skip',0))}
    else: W=np.array(m['weights']); head={'version':m['version'],'architecture':m['architecture'],'config':m['config'],'sample_rate':48000}
    j=json.dumps(head,separators=(',',':')).encode(); j+=b' '*(-len(j)%4); return b'KNM1'+struct.pack('<I',len(j))+j+W.astype(np.float32).tobytes()
os.makedirs(D+'amp',exist_ok=True)
cat=[]; seen=set()
for f,n,k,g,kn in R:
    if not os.path.exists(f): print('CHYBÍ',f); continue
    i=slug(n); assert i not in seen,i; seen.add(i); open(f'{D}amp/{i}.bin','wb').write(pack(f,kn)); cat.append(dict(id=i,n=n,k=k,g=g,src=('NAM_models: '+os.path.basename(f)[:8].strip() if f.startswith(N) else 'TONE3000' if f.startswith(W) else 'GuitarML ToneLibrary')))
out=subprocess.check_output([PROBE,D]+[c['id'] for c in cat],text=True).splitlines()
for c,l in zip(cat,out):
    i,trim,gain,cpu,br=l.split(); assert i==c['id']; c['t']=round(float(trim),1); c['d']=round(float(gain),2); c['c']=round(float(cpu),1); c['b']=round(float(br),1)
open(D+'trims.txt','w').write('\n'.join(f"{c['id']} {c['t']}" for c in cat)+'\n')
json.dump(cat,open(D+'katalog.json','w'),ensure_ascii=False,separators=(',',':'))
print(len(cat),'modelů')
