/* ------ songs made here: a style, a few wishes, chance; nothing is fetched. A style is a line of STYLES, its rhythms are strings of a bar:
 * drums  X hard, x normal, o soft, g ghost, 2 3 4 repeated; bass  1 3 5 7 of the chord, 8 the octave, b just below the next one, ~ held;
 * chords  X the chord, o softer, 1-4 one of its notes, ~ held. | between bars, / between choices. ------ */
const GEN=(()=>{
const LN={k:0,K:1,s:2,c:3,h:4,o:5,p:6,r:7,S:8,l:9,t:10,C:11,R:12,z:13,g:14,w:15};
const BEAT={
 house:'k X---X---X---X---;c ----X-------X---;h x-o-x-o-x-o-x-o-/oxo-oxo-oxo-oxoo;o --x---x---x---x-;z ogogogogogogogog;r ------o--o------/---o--o---o-----',
 deep:'k X---X---X---X---;r ----x-------x---;c ----o-------x---;h --x---x---x---x-/--x-o-x---x-o-xo;z gogogogogogogogo;g ---o--o-----o---/------o--o---o--',
 tech:'k X---X---X---X---;c ----x-------x---/------------x---;o --x---x---x---x-;h xgogxgogxgogxgog;r ---o------o--o--/--o--o----o-----;t ----------o-----/-------------oo-',
 minimal:'k X---X---X---X---;r ---o------o-----/----o-----o-----;h --o---o---o---o-;c ------------o---;z g-g-g-g-g-g-g-g-;w -------g--------/',
 trance:'k X---X---X---X---;c ----X-------X---;o --X---X---X---X-;h ogogogogogogogog;z g-ogg-ogg-ogg-og',
 psy:'k X---X---X---X---;o --x---x---x---x-;c ----x-------x---;h gogogogogogogogo',
 hard:'k X---X---X---X---;K --o---o---o---o-;c ----X-------X---;o --x---x---x---x-;C X---------------',
 electro:'k X-----x---x-----/X--x--x---x-----;s ----X-------X---;h xoxoxoxoxoxoxoxo;w --------o--o--o-/;o --------------x-',
 garage:'k X---------x-----/X------x--x-----;s ----X-------X---;h --x---xo--x---xo/x-xo--xo--xo--xo;o ------x-------x-;r -------o-o-----o;z g-gog-gog-gog-go',
 dnb:'k X---------x-----/X-x-------x-----;s ----X-------X---;h x-x-x-x-x-x-x-x-;R o---o---o---o---/;S -------g-g----g-',
 jungle:'k X-x-------xx----/X-x-------x--x--;s ----X--g-g--X--g/----X--x-g--X-xg;h xoxoxoxoxoxoxoxo;o --------------x-;g ---o--o----o--o-/',
 dubstep:'k X---------------/X-----x---------;s --------X-------;h x--ox--ox-x-x--o/x-x-3-x-x-x-x-3-;o --------------x-/;p ------o---------',
 breaks:'k X-x-------x-----/X--x--x---x-----;s ----X-------X--o;h x-x-x-x-x-x-x-x-;o ------x---------;S -------g-g------',
 indus:'k X---X---X---X---/X--XX--XX--XX-X-;s ----X-------X---;l ---o--o----o--o-;h xoxoxoxoxoxoxoxo;C X---------------/',
 boom:'k X------x--x-----/X-x----x-x------;s ----X-------X---;h x-x-x-x-x-x-x-x-/x-xox-x-x-xox-x-;S -------g-------g;o --------------o-/',
 trap:'k X-----x---x-----/X--x------x--x--;c --------X-------;s --------x-------;h x-x-x-x-x-x-x-x-/x-x-x-3-x-x-x-x4/x-xxx-x-x-2-x-3-;o ------x---------/;r -----------o--o-/',
 drill:'k X-----x---------|X--x------x-----/X-------x-----x-|--x-------x-----;s ------X-------X-|------X-----X---;h x--x--x-x--x--x-/x--x--3-x--x--2-;c ------x-------x-|------x-----x---;K ----------o-----/',
 phonk:'k X--x--x---x-----/X-----x-x--x----;s ----X-------X---;c ----x-------x---;w x--x--x--x--x-x-/x-xx-xx-x-xx-xx-;h o-o-o-o-o-o-o-o-',
 gfunk:'k X--x---x--x-----/X------x-xx-----;s ----X-------X---;c ----x-------x---;h x-x-x-x-x-x-x-x-;z gogogogogogogogo',
 jersey:'k X---x---x--x--x-/X---X---x--x--x-;c ----x-------x---;h --x---x---x---x-;s ------o---------/;o --------------x-',
 lofi:'k X-----x---x-----/X--x---x--x-----;s ----x-------x---;h o-o-o-o-o-o-o-o-/o-oxo-o-o-oxo-o-;r -------g-------g;o --------------g-/',
 trip:'k X-----x--x------/X--x----x-------;s ----X-------X--g;h x-o-x-o-x-o-x-oo;R o-------o-------/;C o---------------',
 amb:'k o---------------/;z --g---g---g---g-;R ------------g---/;r ----------g-----',
 vapor:'k X-------x-------/X-----x-x-------;s ----X-------X---;h x---x---x---x---;t --------------oo/;c ----o-------o---',
 disco:'k X---X---X---X---;s ----X-------X---;c ----x-------x---;o --x---x---x---x-;h xoxoxoxoxoxoxoxo;g ---o--o----o--o-/',
 funk:'k X-x-------x--x--/X--x------x-----;s ----X--g-g--X--g;h x-x-x-x-x-x-x-x-/xoxoxoxoxoxoxoxo;o --------------x-;g ------o---o-----/',
 soul:'k X-----x---x-----/X--x------x-----;s ----X-------X---;h x-x-x-x-x-x-x-x-;z g-o-g-o-g-o-g-o-;C o---------------/',
 rnb:'k X------x--x-----/X-----x------x--;c ----X-------X---;h x-x-x-x-x-x-x-x-/x-x-x-x-x-x-x-3-;r --------o-----o-/;o --------------o-',
 swing:'k o---o---o---o---/o-----------o---;R x---x--ox---x--o;p ----x-------x---;s ------g--------g/-------g--g-----',
 gospel:'k X--x---x--x-----;s ----X-------X--x;h x-x-x-x-x-x-x-x-;z ogogogogogogogog;c ----x-------x---;C o---------------',
 blues:'k X---------x-----/X-----x-x-------;s ----X-------X---;h x--ox--ox--ox--o;C o---------------/',
 onedrop:'k --------X-------;s --------X-------;r --------x-------/;h x-x-x-x-x-x-x-x-/xoo-xoo-xoo-xoo-;o --------------o-;g ---------o-o--o-/',
 dub:'k --------X-------/X---X---X---X---;r --------x-------;s --------x-------/------------o---;h x-xox-x-x-xox-x-;t ------------2-o-/',
 dancehall:'k X-----X---x-----/X--x--x---X-----;s ---x--x-----x---/------x-----x---;h x-x-x-x-x-x-x-x-;r --------x--x--x-/;z gogogogogogogogo',
 dembow:'k X---X---X---X---;s ---X--X----X--X-;r ---x--x----x--x-/;h x-x-x-x-x-x-x-x-;z g-g-g-g-g-g-g-g-',
 afro:'k X-----x---x-----/X--x--x---x-----;r x--x---x--x-x---/---x--x---x-x---;s ------------x---/----o-------x---;z xoxoxoxoxoxoxoxo;g --o---oo--o---oo;h --x---x---x---x-',
 ama:'k X---X---X---X---/X---------------;z xoxoxoxoxoxoxoxo;r ---x--x---x--x--/---o--o--x----x-;o --o---o---o---o-;g ---------o-o---o/------o----oo---;c ------------o---',
 salsa:'r ---x---x---x-x--|--x---x-----x---/x--x---x----x---|----x---x-------;w x---x---x---x---;g --x---xx--x---xx;k ------o-------o-;z xgogxgogxgogxgog;t --------------oo/',
 bossa:'k X--xX--xX--xX--x/o--oo--oo--oo--o;r x--x--x---x--x--/x--x--x---x--x--;h x-x-x-x-x-x-x-x-;z ogogogogogogogog',
 cumbia:'k X---X---X---X---;z x-oox-oox-oox-oo;w x---x-x-x---x-x-/;r ----x-------x---;g --x---x---x---xx',
 samba:'k o--Xo--Xo--Xo--X;l ----x-------x---;r x-x-xx-x-x-xx-x-/x-xx-x-x-xx-x-x-;z xooxxooxxooxxoox;g --o--oo---o--oo-;h --o---o---o---o-',
 zouk:'k X--x--x-X--x--x-;r x--x--x-x--x--x-;s ------x-------x-/;h x-xxx-xxx-xxx-xx;c ----o-------o---',
 gqom:'k X--x--x---x--x--/X--X--X---------;c ------------x---;l ---o-----o----o-;z g-g-g-g-g-g-g-g-;w ------o-----o---/;r --o----o--------',
 baile:'k X--x---x--x-----/X-----x---x-----;c ---x--x-----x---;s ---x--x-----x-x-;t ----------o---oo;g x--x--x---x-x---',
 rai:'k X-----x-X-------/X---x---X-----x-;s ----x-----x-x---;g x-oxx-oxx-oxx-ox;z xoxoxoxoxoxoxoxo;c ----x-------x---',
 orient:'k X-----X-X-------/X-x---x-X---x---;g --x-x-----x-x-oo/x-xx--x-x-x-x-oo;r ----------o---o-;z ogogogogogogogog;h --o---o---o---o-',
 flam:'c x--x--x-x-x-/;g X-ooX-oX-oXo;k X-----X-----;r --o--o-o-o-o',
 jig:'k X-----X-----/X-----X--x--;s ---x-----x--/;z xooxooxooxoo;h --o--o--o--o;g ---o--x---oo/',
 bhangra:'k X-----x-X-----x-/X--x--x-X--x--x-;g x-xx-xx-x-xx-xx-;l --o--o----o--o--;c ----x-------x---;z xoxoxoxoxoxoxoxo',
 pop:'k X-------x-x-----/X-----x-x-------/X---X---X---X---;s ----X-------X---;h x-x-x-x-x-x-x-x-;c ----x-------x---;C o---------------/',
 synthw:'k X---X---X---X---/X-------X-x-----;s ----X-------X---;h x-x-x-x-x-x-x-x-;t --------------xx/;C o---------------/',
 wave:'k X---x---X-x-----/X--x----X-x-----;s ----X-------X---;h xoxoxoxoxoxoxoxo;o --------------x-',
 rock:'k X-------X-x-----/X-x-----X-------;s ----X-------X---;h X-x-X-x-X-x-X-x-;C X---------------|----------------',
 punk:'k X---X---X---X---/X--x--x-X--x--x-;s --X---X---X---X-/----X-------X---;h X-X-X-X-X-X-X-X-;C X---------------|----------------',
 metal:'k XxXxXxXxXxXxXxXx/X-xxX-xxX-xxX-xx/X--X--X--X--X-X-;s ----X-------X---;C X-------x-------/;R x---x---x---x---',
 country:'k X-------X-------;s --x---x---x---x-/----x-------x---;h x-oox-oox-oox-oo;r ----o-------o---/',
 chip:'k X---X---X---X---/X-----x-X---x---;s ----X-------X---;h x-xxx-xxx-xxx-xx',
 cine:'k X---------------/X-----x---------;l X-------x-------/X--x--x-X-------;t ------------x-x-/;C X---------------|----------------;z g-g-g-g-g-g-g-g-',
 horror:'k x---x-----------/;r ------------g---;z g---------g-----;C o---------------|----------------/',
 waltz:'k X-----------;s ----x---x---;h x---x---x---;R o-----------'};
const BASS={
 house:'1--1--1-1--1--5-/1---1--1--1-8---/--1---1---1---1-',off:'--1---1---1---1-/--1~--1~--1~--8~',tech:'1-11--1---1--1--/--1--11---1-1-8-',
 roll:'-111-111-111-111/-111-118-111-111',psy:'-111-111-111-111',root:'1~~~~~~~~~~~~~~~',long:'1~~~~~~~~~1~~~~~/1~~~~~~~~~~~5~~~',acid:'1-18-1-1b-1-8-31/11-1-81-1-1-b-81',
 ukg:'1~~---1~-~8~--b-/1~---~5~--1~--8-',dnb:'1~~~~~1~~~~~5~~~/1~~~--1~8~~~--b~',wob:'1~~~~~~~1~~~8~~~/1~~~5~~~1~~~~~~~',brk:'1-1---1---1--8--/1--1--8-1-----5-',
 boom:'1~~----1--1~----/1~-1---5--1~--b-/1~~~--1~--8~-5--',t808:'1~~~~~1~~~1~~~~~/1~~~~~~~1~~1~~5~/1~~1~~~~~~1~~8~~',drill:'1~~~~~8~~~~~~~5~/1~~1~~~~~~8~~~b~',phonk:'1~~1~~1~~~1~~~~~/1~-1~-1~8~-1~-1~',
 gfunk:'1~~1---1--5~7~8-/1~--1--8--7~5---',jersey:'1~~~1~~~1~~1~~1~',lofi:'1~~~~---~-1~~~5~/1~~~~~-~1~~---b~',dis:'1-8-1-8-1-8-1-8-/1-8-1-8b1-8-5-8-',
 funk:'1--1--8-1---7-8-/1-1---8-----5-7-/1--5--7-8--1--b-',soul:'1~~--5~-1~--3~5~/1~~--1~5~--8~-b-',walk:'1~~-3~~-5~~-b~~-/1~~-5~~-3~~-b~~-/8~~-7~~-5~~-b~~-',shuf:'1--13--35--57--5/1--15--58--57--5',
 reg:'1~~---3~5~~---1-/1~-1~---5~--3~--/--1~--5~1~------',dub:'1~~~--3~5~~-----/1~~---~-1~-3~5~-',dh:'1~~~~~1~~~1~~~~~/1~----5~--1~----',dem:'1~~---5~1~~---5~/1~-1~-8~1~-1~-5~',
 afro:'1~----1~--5~----/1~-3~-5~----8~--',log:'---1~-1---8~--5-/1~----1~--8~-1--/---1~~5---1~-8--',tum:'------5~~~~~8~~~|~~~~~~5~~~~~1~~~/1~~~~~5~~~~~8~~~',bos:'1~~-~-5~5~~-~-1~/1~~~~-5~5~~~~-1~',
 cum:'1~~---5~8~~---5~/1~~~--5~1~~~--5~',sam:'1~~5~~~~1~~5~~~~/1~-15~-51~-15~-5',zk:'1~~-~-5~1~~-~-5~',ori:'1~~---1~5~~-3~~-/1~~~--1~--5~3~1-',
 pop:'1-1-1-1-1-1-1-1-/1~~~~~1~~~1~~~~~/1~~~--1~1~~~--5~',six:'1-1-1-1-1-1-1-1-/1-111-111-111-11',eig:'1-1-1-1-1-1-1-1-',met:'1111111111111111/1-111-111-111-11/1--1--1--1--1-1-',ctry:'1~~-----5~~-----',
 chip:'1-8-1-8-1-8-1-8-/1-118-111-118-11',ost:'1-1-1-1-1-1-1-1-/1~~~~~~~1~~~~~~~',w12:'1~~~~~~~~~~~',jig:'1~~---5~~---/1~~5~~8~~5~~',fl:'1~~---1~~-5-'};
const CHD={
 pad:'X~~~~~~~~~~~~~~~',pad2:'X~~~~~~~~~X~~~~~/X~~~~~~~~~~~o~~~',hstab:'--X---X---X---X-/X--X--X---X--X--/---X--X---X--o--',dstab:'---X~-----X~----/X~-----X~-------/------X~---o--X~',tstab:'---X-------o----/--o--X-----o----/X-----o---------',
 rave:'X--X--X-X--X--X-/X-X--X--X--X-X--',gate:'X-XXX-XXX-XXX-XX/X-X-X-X-X-X-X-X-',arp8:'1-2-3-4-3-2-1-2-/1-3-2-4-1-3-2-4-',arp16:'1234123412341234/1323142313231423/1234432112344321',
 lofi:'X~~~~~----o~~~--/--X~~~~---o~~~~-/X~~-~-o~~~~-----',boom:'X~~-------o~----/--X~------X~----/X~~~~~----------',comp:'---X~-----X-----/X-----X~----o---/------X~~-----o-',
 fk:'--o---Xo---o--X-/X--o--X---oX----/--X-o--X-o--X-o-',dis:'--Xo--Xo--Xo--Xo/X--X--Xo--X-X---',sk:'----X-------X---/----X-o-----X-o-',sk8:'--X---X---X---X-',bub:'--Xo--Xo--Xo--Xo',
 mont:'X-X--X-X-X--X-X-|X--X-X-X--X-X-X-/1-34-3-41-34-3-4|-34-3-41-34-3-4-',bos:'X~-X~--X~--X~---/X~--X~-X~--X~---',strum:'X-o-Xoo-X-o-Xoo-/X---X-oX-oX-X-o-',pow:'X-X-X-X-X-X-X-X-/X~~~X~X~~~X~X~~~/X--X--X~X--X--X~',chug:'X-ooX-ooX-ooX-oo/X--X--X--X--X-X-/X~~~~~~~ooooX-X-',
 pop:'X~~~~~X~~~X~~~~~/X~~~X~~~X~~~X~~~/X~~~~~~~X~~~~~~~',boomchk:'--X---X---X---X-/--Xo--Xo--Xo--Xo',afro:'---X--X---X-X---/X--X---X--X-----',ama:'X~~~~~----o~~~--/---X~-------X~--',zk:'---X--X----X--X-',
 w12:'----X---X---/X~~~X~~~X~~~',a12:'1-2-3-2-3-2-/1-3-4-3-4-3-',jig:'X--o--X--o--/1-23-21-23-2',fl:'X-oX-oX-X-o-/X-oooX-oX-Xo',ost:'1-2-3-2-1-2-3-2-/1-1-2-1-3-1-2-1-',tre:'X~~~X~~~X~~~X~~~/oooooooooooooooo'};
/* ways through the scale, a chord a bar */
const PRG={min:'0536 0353 0565 0526 0634 5600 0326 0564',dark:'0054 0010 0505 0051 0044',flat:'0000 0033 0066 0055 0003',maj:'0453 0534 3405 0304 0354 5304 0143',jazz:'1405 0514 2514 0314 1425',blue:'0304 0003 0034',dor:'0303 0330 0632 0353',anda:'0654 0101 0121 0012',epic:'0526 5605 0365 0246'};
const MODE={min:[0,2,3,5,7,8,10],maj:[0,2,4,5,7,9,11],dor:[0,2,3,5,7,9,10],mix:[0,2,4,5,7,9,10],phr:[0,1,3,5,7,8,10],har:[0,2,3,5,7,8,11],lyd:[0,2,4,6,7,9,11],hij:[0,1,4,5,7,8,10]};
const FWS={min:2,maj:1,dor:3,mix:4,phr:8,har:7,lyd:9,hij:0};
/* name; bpm; swing; mode; ways; notes in a chord (3, 7, 9, 5 the fifth alone); kits; beat; bass; its sounds; chords; sounds; tune; sounds; reverb, echo, ducking */
const STYLES={Club:`
House;120-126;12;min,dor;min,dor;7;HOUSE,909;house;house,off;FAT BASS,FUNK BASS,FM BASS;hstab;HOUSE ORGN,M1 PIANO,MIN7 STAB;riff;VOX PAD,PWM LEAD,HORN STAB;40,18,40
Deep house;118-123;18;dor,min;dor,min;9;D.HOUSE,HOUSE;deep;house,long;SUB BASS,ROUND BASS;dstab;MIN7 STAB,RHODES,DUB CHORD;bell;VIBES,FM PLUCK,SOUL OOH;56,34,40
Tech house;124-128;14;min,phr;flat,dark;3;TIGHT,909;tech;tech;FAT BASS,ROUND BASS,MONO BASS;tstab;MIN STAB,RAVE STAB,CLAV;riff;RESO PLUCK,TRAP PLUCK;24,20,40
Filter house;122-126;8;min,dor;min;9;DISCO,HOUSE;disco;dis,funk;BASS GTR,FUNK BASS;dis;80S POLY,STRING STB,MIN7 STAB;riff;TALKBOX,SAW PAD;30,14,64
Acid house;120-127;0;min,phr;flat;3;909,606;house;acid;ACID 303;tstab;RAVE STAB,MIN STAB;none;RESO PLUCK;26,30,20
Techno;128-136;0;phr,min;flat,dark;3;TECHNO,909;tech;roll,tech;FAT BASS,MONO BASS,FM BASS;tstab;DUB CHORD,RAVE STAB;riff;RESO PLUCK,CZ RESO;44,40,50
Melodic techno;120-125;0;min;min,epic;3;TECHNO,D.HOUSE;trance;off,roll;SAW BASS,REESE;pad;SAW PAD,ATMOS PAD,WARM PAD;arp;FM PLUCK,TRAP PLUCK,RESO PLUCK;70,48,50
Minimal;122-128;10;phr,min;flat;3;MINIMAL;minimal;tech,off;SUB BASS,ROUND BASS;tstab;DUB CHORD,WOOD BARS;bell;WOOD BLOCK,XYLOPHONE,FM PLUCK;34,44,30
Trance;134-140;0;min;min,epic;3;909,TECHNO;trance;roll,off;SAW BASS,FAT BASS;gate;SUPERSAW,SAW PAD;arp;SUPERSAW,TRAP PLUCK;70,40,64
Psytrance;140-146;0;phr,har;flat,anda;3;TECHNO,TIGHT;psy;psy;MONO BASS,FAT BASS;tstab;RESO PLUCK,CZ RESO;riff;ACID 303,CZ RESO;40,40,30
Hardstyle;148-152;0;min;min,epic;3;INDUSTR,TECHNO;hard;off;808 DIRTY,FAT BASS;pad2;HOOVER,SUPERSAW;mel;SUPERSAW,SYNC LEAD;50,20,60
Electro;124-132;0;min,phr;flat,dark;3;ELECTRO,808;electro;brk,six;MONO BASS,CZ BASS;tstab;CZ RESO,ROBOT,MIN STAB;riff;CZ LEAD,SQR LEAD;30,30,10
UK garage;130-134;42;min,dor;min,dor;7;GARAGE;garage;ukg;SUB BASS,REESE,ROUND BASS;dstab;M1 PIANO,HOUSE ORGN,RHODES;riff;VOX PAD,SOUL OOH,FM PLUCK;36,24,30
Drum & bass;172-176;0;min,dor;min,dor;7;TIGHT,BRIGHT;dnb;dnb;REESE,SUB BASS;pad;ATMOS PAD,GLASS PAD,RHODES;bell;SOUL OOH,FM PLUCK,VIBES;60,34,30
Jungle;162-170;0;min,dor;min,flat;7;JUNGLE;jungle;dnb,dub;SUB BASS,808 BOOM;pad;WARM PAD,CZ PAD;bell;RAVE STAB,FLUTE DUST;50,40,20
Dubstep;138-142;0;phr,min;dark,flat;3;DUBSTEP;dubstep;wob;WOBBLE,REESE;pad;DARK STR,ATMOS PAD;riff;RESO PLUCK,HOOVER;50,30,20
Breakbeat;128-136;0;min,mix;flat,dor;7;BRIGHT,ACOUSTIC;breaks;brk,acid;FAT BASS,ACID 303;rave;RAVE STAB,HORN STAB,M1 PIANO;riff;HOOVER,SQR LEAD;30,24,20
Hyperpop;150-165;0;maj,min;maj,epic;3;HYPER,GLITCH;trap;t808;808 DIRTY,808 SLIDE;gate;SUPERSAW,CHIP CHORD;mel;SYNC LEAD,GAME LEAD,PWM LEAD;40,24,60
Industrial;110-130;0;phr;dark,flat;5;INDUSTR;indus;six,tech;808 DIRTY,REESE;chug;NZ METAL,HOOVER;riff;NZ ARCADE,CZ RESO;40,24,0`,'Hip-hop':`
Boom bap;86-94;30;min,dor;dor,min;7;BOOMBAP,DUST;boom;boom;UP BASS,DEEP BASS;boom;DUSTY PNO,RHODES,WURLI;bell;HORN STAB,VIBES,LOFI FLUTE;22,12,0
Trap;136-148;0;min,har,phr;dark,min;3;TRAP,808;trap;t808;808 BOOM,808 DIRTY,808 SLIDE;pad;DARK STR,CHOIR AAH,ATMOS PAD;mel;TRAP BELL,MUSIC BOX,TRAP PLUCK;44,24,10
Drill;140-146;0;min,phr,har;dark,min;3;DRILL;drill;drill;808 SLIDE;pad;DARK STR,STR CLOUD,GRAND PNO;mel;MUSIC BOX,GRAND PNO,NYLON PICK;44,24,0
Phonk;130-145;0;phr,min;dark,flat;3;PHONK;phonk;phonk;808 DIRTY;pad;DARK STR,CZ STRING;riff;1BIT BEEP,SQR LEAD,CZ LEAD;34,14,10
G-funk;90-98;14;min,dor;dor,min;7;80S,808;gfunk;gfunk;MONO BASS,BASS GTR;comp;RHODES,WURLI,CLAV;mel;G-FUNK LD;30,20,0
Plugg;136-150;0;maj,lyd;maj,jazz;9;TRAP,808;trap;t808;PLUGG BASS,808 BOOM;pad2;RHODES,GLASS PAD;mel;PLUGG BELL,GLOCKEN,CELESTA;50,34,0
Cloud rap;124-140;0;min,dor;min;9;TRAP,LO-FI;trap;t808;808 BOOM,SUB BASS;pad;ATMOS PAD,SHIMMER,VOX PAD;bell;FLUTE DUST,VIBE HAZE,PAN FLUTE;80,50,10
Jersey club;134-140;0;min,maj;min,maj;7;GARAGE,TIGHT;jersey;jersey;808 BOOM,SUB BASS;dstab;MIN7 STAB,M1 PIANO,SUPERSAW;riff;SOUL OOH,TRAP PLUCK;30,24,30`,Calme:`
Lo-fi;72-84;34;dor,maj;jazz,dor;9;LO-FI,DUST;lofi;lofi;UP BASS,DEEP BASS;lofi;LOFI KEYS,RHODES,DUSTY PNO;bell;VIBES,LOFI FLUTE,KALIMBA;40,18,24
Chillwave;84-98;6;maj,dor;maj,dor;9;80S,LO-FI;vapor;long,pop;SAW BASS,SUB BASS;pad;80S POLY,WARM PAD;mel;WAVE LEAD,PWM LEAD,CZ LEAD;70,40,40
Ambient;60-74;0;lyd,maj,dor;maj,dor;9;AMBIENT;amb;root;SINE PAD,SUB BASS;pad;SHIMMER,WARM PAD,STR CLOUD,GLASS PAD;bell;VIBE HAZE,GLASS BOWL,CELESTA;110,70,0
Trip-hop;74-88;16;min,har;dark,min;7;DUST,DEEP;trip;boom,lofi;DEEP BASS,SUB BASS;boom;RHODES,DUSTY PNO,STRING STB;bell;PAN FLUTE,BOWED MTL,FLUTE DUST;56,36,0
Vaporwave;66-80;0;maj,lyd;jazz,maj;9;80S,VINTAGE;vapor;long;FM BASS,CZ BASS;pad2;DX RHODES,GLASS PAD,80S POLY;mel;WARM PAD,FLUTE DUST,PAN FLUTE;90,40,20
Meditation;54-64;0;lyd,maj;maj,flat;5;AMBIENT;amb;root;TANPURA,SINE PAD;pad;DRONE,CHAPEL,CHOIR AAH;bell;GLASS BOWL,BIG BELL,PHYS HARP;120,60,0`,Groove:`
Disco funk;112-122;0;dor,min;dor,min;9;DISCO;disco;dis;BASS GTR,FUNK BASS;dis;80S POLY,MUTED GTR,CLAV;mel;ENSEMBLE,STRING STB,TALKBOX;30,10,30
Funk;96-112;8;dor,mix;flat,dor;9;ACOUSTIC,TIGHT;funk;funk;BASS GTR,FUNK BASS;fk;CLAV,MUTED GTR,DIRTY B3;riff;HORN STAB,BRASS SECT;20,8,0
Soul;78-96;18;maj,mix;maj,jazz;7;VINTAGE,ACOUSTIC;soul;soul;BASS GTR,UP BASS;comp;SOUL ORGAN,WURLI,RHODES;mel;BRASS SECT,SOUL OOH;30,8,0
R&B;64-84;14;min,maj;jazz,min;9;808,TRAP;rnb;t808,soul;808 BOOM,SUB BASS;pad2;RHODES,TINE EP,80S POLY;bell;SOUL OOH,FM PLUCK,TALKBOX;44,24,10
Jazz;58-90;56;dor,maj,mix;jazz;9;JAZZ;swing;walk;UP BASS;comp;GRAND PNO,JAZZ ORGAN,NYLON GTR;mel;VIBES,HORN STAB,GRAND PNO;30,6,0
Gospel;74-104;20;maj,mix;maj,jazz;9;ACOUSTIC,BRIGHT;gospel;soul;BASS GTR,ROUND BASS;pop;GOSPEL,GRAND PNO;mel;CHOIR AAH,SOUL OOH;50,6,0
Blues;64-92;60;mix;blue;7;ACOUSTIC,VINTAGE;blues;shuf,walk;UP BASS,BASS GTR;comp;DIRTY B3,DUSTY PNO,STEEL GTR;mel;HARMONICA,STEEL GTR;26,8,0`,Monde:`
Reggae;70-82;14;min,maj,dor;dor,maj,min;3;VINTAGE,ACOUSTIC;onedrop;reg;ROUND BASS,BASS GTR;sk;REGGAE ORG,WURLI,MUTED GTR;bell;HARMONICA,HORN STAB,TALKBOX;34,24,0
Dub;68-76;14;min,dor;flat,dor;3;DEEP,VINTAGE;dub;dub;SUB BASS,ROUND BASS;sk;DUB CHORD,REGGAE ORG;bell;HARMONICA,DUB CHORD,FLUTE DUST;60,80,0
Dancehall;90-104;0;min,phr;min,flat;3;DEMBOW,TIGHT;dancehall;dh;808 BOOM,ROUND BASS;sk8;WURLI,M1 PIANO;riff;PWM LEAD,TRAP PLUCK;24,18,0
Reggaeton;88-98;0;min,har;min;3;DEMBOW;dembow;dem;808 BOOM,SUB BASS;pad2;NYLON GTR,WARM PAD;mel;TRAP PLUCK,NYLON PICK,PAN FLUTE;36,24,20
Afrobeats;98-110;10;min,maj,dor;maj,min;7;AFRO;afro;afro;SUB BASS,ROUND BASS;afro;AFRO KEYS,MUTED GTR;riff;KALIMBA,PAN FLUTE,THUMB PNO;34,20,10
Amapiano;110-115;12;min,dor;jazz,min;9;AMAPIANO;ama;log;808 BOOM,FM BASS;ama;RHODES,M1 PIANO;riff;KALIMBA,PAN FLUTE,VOX PAD;44,24,16
Gqom;124-128;0;phr,min;flat,dark;3;TRIBAL,AFRO;gqom;long;SUB BASS,808 BOOM;pad;DARK STR,DRONE;riff;VOX PAD,ROBOT;44,30,20
Salsa;88-104;0;min,har,dor;dor,anda;3;LATIN;salsa;tum;UP BASS,BASS GTR;mont;GRAND PNO,M1 PIANO;riff;BRASS SECT,HORN STAB;26,0,0
Bossa nova;64-76;0;maj,dor;jazz;9;JAZZ,LATIN;bossa;bos;UP BASS;bos;NYLON GTR,NYLON PICK;mel;VIBES,PAN FLUTE,SOUL OOH;34,6,0
Samba;96-110;0;maj,dor;jazz,maj;7;LATIN,TRIBAL;samba;sam;BASS GTR,UP BASS;boomchk;NYLON GTR,MUTED GTR;mel;PAN FLUTE,HORN STAB;26,6,0
Cumbia;88-100;0;min,har;min,dor;3;LATIN;cumbia;cum;BASS GTR,UP BASS;boomchk;ACCORDION,DRAWBARS;mel;ACCORDION,PAN FLUTE;30,14,0
Zouk;86-100;0;maj,min;maj,min;7;LATIN,TIGHT;zouk;zk;ROUND BASS,BASS GTR;zk;DX RHODES,MUTED GTR;mel;STEEL DRUM,PAN FLUTE,CZ LEAD;40,18,0
Baile funk;128-136;0;phr,min;flat,dark;3;DEMBOW,808;baile;brk,phonk;808 DIRTY,808 BOOM;tstab;ACCORDION,HORN STAB;riff;PAN FLUTE,1BIT BEEP,BRASS SECT;20,10,0
Raï;98-116;0;har,hij;anda,min;3;LATIN,ELECTRO;rai;ori,cum;BASS GTR,ROUND BASS;boomchk;ACCORDION,ENSEMBLE;mel;ACCORDION,CZ LEAD;36,20,0
Oriental;84-108;0;hij,har;anda,flat;5;TRIBAL,LATIN;orient;ori;UP BASS,ROUND BASS;pad;ENSEMBLE,DARK STR;mel;KOTO,SITAR,NYLON PICK;44,20,0
Bollywood;92-112;0;hij,har,min;anda,min;3;TRIBAL,LATIN;bhangra;ori,pop;ROUND BASS,BASS GTR;pad2;ENSEMBLE,STRING STB;mel;SITAR,PAN FLUTE;40,18,0
Flamenco;84-108;0;phr,hij;anda;3;LATIN;flam;fl;UP BASS;fl;NYLON GTR;mel;NYLON PICK,NYLON GTR;36,4,0
Celtic;96-116;0;mix,dor,maj;maj,dor;3;ACOUSTIC,TRIBAL;jig;jig;UP BASS;jig;STEEL GTR,PHYS HARP;mel;PAN FLUTE,PHYS HARP;44,8,0`,'Pop et rock':`
Pop;96-122;0;maj,min;maj,epic;3;BRIGHT,ACOUSTIC;pop;pop;BASS GTR,ROUND BASS;pop;GRAND PNO,M1 PIANO,80S POLY;mel;FM PLUCK,PWM LEAD,GLOCKEN;36,14,24
Synthwave;84-112;0;min,dor;min,epic;3;SYNTHWV,80S;synthw;six,eig;SAW BASS,MONO BASS;pad;80S POLY,SYN BRASS;mel;PWM LEAD,SQR LEAD,CZ LEAD;60,34,40
Synth-pop;108-126;0;maj,min;maj,min;3;80S,ELECTRO;wave;eig,dis;SAW BASS,CZ BASS;arp8;80S POLY,CZ BRASS;mel;SQR LEAD,GLOCKEN;40,20,20
New wave;120-140;0;min,dor;min,dor;3;80S,VINTAGE;wave;eig,six;BASS GTR,CZ BASS;strum;MUTED GTR,STEEL GTR;mel;ENSEMBLE,CZ LEAD;44,24,0
Rock;112-136;0;mix,min;maj,blue,min;5;ACOUSTIC,BRIGHT;rock;eig,pop;BASS GTR;pow;STEEL GTR,POWER STAB,ROCK ORGAN;mel;FAT LEAD,ROCK ORGAN;26,6,0
Punk;164-184;0;maj,mix;maj,blue;5;ACOUSTIC,BRIGHT;punk;eig;BASS GTR;pow;POWER STAB,STEEL GTR;riff;FAT LEAD;14,0,0
Metal;120-170;0;phr,har,min;dark,anda;5;ACOUSTIC,INDUSTR;metal;met;BASS GTR,SAW BASS;chug;POWER STAB;riff;SYNC LEAD,FAT LEAD;20,6,0
Indie;100-128;0;maj,dor;maj,dor;7;VINTAGE,DUST;pop;eig,pop;BASS GTR,SAW BASS;arp8;STEEL GTR,NYLON GTR,WURLI;mel;WAVE LEAD,GLOCKEN;44,20,0
Country;92-124;10;maj,mix;maj,blue;3;ACOUSTIC;country;ctry;UP BASS,BASS GTR;boomchk;STEEL GTR,BANJO;mel;HARMONICA,STEEL GTR,BANJO;24,6,0`,'Jeux et films':`
Chiptune;120-160;0;maj,min;maj,epic,min;3;CHIP,ARCADE;chip;chip;NES BASS,GB BASS;arp16;CHIP CHORD,8BIT ARP;mel;GAME LEAD,WAVE LEAD;8,14,0
Boss fight;150-172;0;har,phr;dark,anda;5;ARCADE,CHIP;punk;met,six;NES BASS,SAW BASS;arp16;8BIT ARP,SQR LEAD;mel;GAME LEAD,SYNC LEAD;16,14,0
Cinematic;70-90;0;min,har;epic,min;3;TRIBAL,DEEP;cine;ost,long;SAW BASS,SUB BASS;tre;ENSEMBLE,STR CLOUD;mel;CHOIR AAH,GRAND PNO,HORN CLOUD;90,20,0
Epic;110-140;0;min,har;epic;3;TRIBAL,INDUSTR;cine;ost;SAW BASS,MONO BASS;ost;STRING STB,ENSEMBLE;mel;BRASS SECT,CHOIR AAH;80,14,0
Horror;60-84;0;phr,har,hij;dark,anda;3;AMBIENT,GLITCH;horror;root;DRONE,REESE;pad;DARK STR,BOWED MTL;bell;MUSIC BOX,CELESTA,TUBE BELL;110,60,0
Waltz;88-120;0;maj,har;maj,min;3;JAZZ,ACOUSTIC;waltz;w12;UP BASS;w12;GRAND PNO,ENSEMBLE,ACCORDION;mel;MUSIC BOX,ENSEMBLE,ACCORDION;50,6,0`};
const ALL=Object.entries(STYLES).flatMap(([g,t])=>t.trim().split('\n').map(l=>{const [n,b,sw,m,pr,ty,kit,bt,ba,bs,cd,cs,ld,ls,fx]=l.split(';'),L=s=>s.split(','),q=b.split('-');
  return{g,n,lo:+q[0],hi:+q[1],sw:+sw,m:L(m),pr:L(pr),ty:+ty,kit:L(kit),bt,ba:L(ba),bs:L(bs),cd:L(cd),cs:L(cs),ld,ls:L(ls),fx:L(fx).map(Number),bar:/^[^;]* [^\/|;]{12}([\/|;]|$)/.test(BEAT[bt])?12:16}}));
/* chance that can be found again */
const dice=s=>{let a=s>>>0;const f=()=>{a=a+0x6D2B79F5>>>0;let t=Math.imul(a^a>>>15,1|a);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296};f.of=L=>L[Math.floor(f()*L.length)];f.in=(a,b)=>a+Math.floor(f()*(b-a+1));return f};
const one=(R,t)=>R.of(t.split('/')).split('|');                          /* one choice, its bars */
/* o: style, mood (0 as the style goes, 1 dark, 2 bright), force 0..2, whole (four sections), bpm, key, kit, snd [3], tune 0..2, seeds {h, d, b, c, l} */
function write(o){const solo=!o.whole,st=ALL.find(s=>s.n===o.style)||ALL[0],H=dice(o.seeds.h*7919+11),B=st.bar,LEN=4*B;
  const dark=['phr','har','hij','min','dor'],light=['lyd','maj','mix','dor'];let ms=st.m;if(o.mood){const w=(o.mood===1?dark:light).filter(m=>st.m.includes(m)&&(m!=='dor'||st.m.length<3));ms=w.length?w.slice(0,2):[o.mood===1?'min':'maj']}
  const mode=H.of(ms),SC=MODE[mode],key=o.key>=0?o.key:H.in(0,11),bpm=o.bpm||H.in(st.lo,st.hi),fam=H.of(st.pr),bad=/maj|lyd|mix/.test(mode)?/min|dark|epic|anda/:/maj|blue/;
  const ways=PRG[bad.test(fam)&&fam!=='epic'?(/maj|lyd|mix/.test(mode)?'maj':'min'):fam].split(' '),W1=H.of(ways),W2=H.of(ways),W3=H.of(ways.concat(W1));
  const DR=dice(o.seeds.d*104729+3),BR=dice(o.seeds.b*15485+5),CR=dice(o.seeds.c*32452+7),LR=dice(o.seeds.l*49979+9);
  const kit=o.kit>=0?o.kit:DR.of(st.kit),snd=[BR.of(st.bs),CR.of(st.cs),LR.of(st.ls)].map((s,i)=>o.snd&&o.snd[i]||s);
  const deg=(d,oct=0)=>key+12*(oct+Math.floor(d/7))+SC[(d%7+7)%7];
  /* a chord near the one before: its notes, low to high, between 52 and 76 */
  const chord=(d,was)=>{const D=st.ty===5?[0,4,7]:st.ty===3?[0,2,4]:st.ty===7?[0,2,4,6]:[0,2,6,8];let N=D.map(k=>deg(d+k)%12);const C=was?was.reduce((a,b)=>a+b)/was.length:63;let best=null,bs=1e9;
    for(let inv=0;inv<N.length;inv++)for(let base=48;base<=60;base+=12){const P=[];let last=base-1;for(let k=0;k<N.length;k++){let n=N[(k+inv)%N.length];while(n<=last)n+=12;P.push(n);last=n}if(st.ty===5&&inv)continue;
      const low=P[0],up=P[P.length-1];if(low<50||up>79)continue;const c=P.reduce((a,b)=>a+b)/P.length,q=Math.abs(c-C)+(was?0:inv*.5);if(q<bs){bs=q;best=P}}return best||N.map(n=>n+60)};
  /* the drums: a beat, chosen lane by lane */
  const lanes=BEAT[st.bt].split(';').map(q=>{const [l,...t]=q.split(' ');return[l,one(DR,t.join(' '))]}).filter(([,b])=>b.some(s=>s&&/[^-]/.test(s))),MAIN=/[ksc]/;
  const drop=new Set(lanes.filter(([l])=>!/[ksch]/.test(l)).filter(()=>DR()<(o.force===0?.55:o.force===1?.2:0)).map(q=>q[0]));
  const calm=/amb|horror|swing|bossa|flam/.test(st.bt),fillAt=DR.of([4,4,6,8]),fillBy=DR.of(['s','S','t','r']);
  /* the bass, chords: a rhythm, a second for the last section; a bar of a rhythm may repeat for two */
  const bp=one(BR,BASS[BR.of(st.ba)]),bp2=one(BR,BASS[BR.of(st.ba)]),cp=one(CR,CHD[CR.of(st.cd)]),cp2=one(CR,CHD[CR.of(st.cd)]);
  /* the tune: a phrase of two bars, answered, then ended */
  const lens=LR()<.5?[2,2,4]:[3,3,2,4],phrase=bars=>{const N=[];let p=0,w=LR.in(-1,2);const end=bars*B,busy=(o.tune===2?.86:.66)+(o.force-1)*.08;if(LR()<.35)p=2;while(p<end-1){let d=LR.of(lens);if(bpm>150)d=Math.max(2,d&~1);if(LR()<busy){N.push([p,Math.min(d,end-p),w]);const j=LR();w+=j<.36?1:j<.72?-1:j<.82?2:j<.92?-2:j<.96?0:4;w=Math.max(-3,Math.min(7,w))}p+=d}return N};
  const TA=phrase(2),TB=phrase(2),riff=(()=>{const N=[],L=[0,2,3,4,6,7],pen=/maj|lyd|mix/.test(mode)?[0,1,2,4,5]:[0,2,3,4,6];let p=LR.of([0,0,2,3]);while(p<B-1&&N.length<(o.tune===2?7:5)){N.push([p,LR.of([1,2,2]),LR.of(pen)]);p+=LR.of([2,3,3,4])}return N})(),
    aw=LR.of([[0,1,2,3],[0,2,1,3],[3,2,1,0],[0,1,2,1]]),as=bpm>132||LR()<.4?1:2,bells=[0,1,2,3].map(()=>{const N=[];let p=LR.of([0,2,4,6]);while(p<B-1&&N.length<(o.tune===2?4:3)){N.push([p,LR.of([2,3,4,6]),LR.of([0,2,4,4,6,7])]);p+=LR.of([4,5,6,8])}return N});
  const lift=LR.of([5,5,6]);
  const sect=role=>{                                                       /* 0 a start, 1 the whole, 2 a break, 3 the last */
    const way=role===2?W2:role===3?W3:W1,E={drum:Array.from({length:LEN},()=>({on:0,l:Array(16).fill(0),r:Array(16).fill(0)})),trk:[0,1,2].map(()=>Array.from({length:LEN},()=>({t:2,n:[],l:[0,0,0,0],r:[0,0,0,0]})))};
    const hit=(i,l,ch)=>{const s=E.drum[i];if(!s||!ch||ch==='-')return;const n=LN[l],lv={X:3,x:0,o:2,g:1}[ch];s.on|=1<<n;s.l[n]=lv===undefined?0:lv;s.r[n]=lv===undefined?Math.min(3,+ch-1):0};
    lanes.forEach(([l,b])=>{if(drop.has(l)&&role!==3)return;if(role===2&&/[kKscCl]/.test(l)&&!calm)return;if(role===0&&!solo&&/[oKSCtwR]/.test(l))return;
      for(let k=0;k<4;k++){const s=b[k%b.length];for(let i=0;i<B;i++){let c=s[i];if(o.force===0&&c==='X')c='x';if(o.force===2&&l==='h'&&c==='-'&&bpm<150&&DR()<.45)c='g';if(o.force===2&&l==='h'&&c==='x'&&i===B-2&&k%2&&DR()<.5)c='2';if(c==='g'&&DR()<.2)c='-';hit(k*B+i,l,c)}}});
    if(!calm&&role!==2||role===2&&!calm){const a=LEN-fillAt;for(let i=a;i<LEN;i++)if(DR()<(role===2?.8:.62)+.1*(o.force-1))hit(i,fillBy,role===2?i-a<fillAt/2?'g':'o':DR()<.5?'x':'o')}
    if(!calm&&o.force&&role&&role!==2)hit(0,'C','x');
    let was=null;const T=E.trk,put=(t,p,len,N,lv)=>{if(p>=LEN||!N.length)return;for(let i=0;i<4;i++)T[t][p]={t:0,n:N.slice(0,4),l:N.slice(0,4).map(()=>lv).concat([0,0,0,0]).slice(0,4),r:[0,0,0,0]};for(let i=1;i<len&&p+i<LEN;i++)T[t][p+i]={t:1,n:[],l:[0,0,0,0],r:[0,0,0,0]}};
    for(let k=0;k<4;k++){const d=+way[k],nx=+way[(k+1)%4],C=chord(d,was),at=k*B;was=C;
      /* bass */
      if(!(role===2&&!calm&&k<2)){const s=(role===3?bp2:bp),q=s[k%s.length],lowest=/808|SUB|DEEP/.test(snd[0])?26:28;let root=deg(d);while(root>=lowest+12)root-=12;while(root<lowest)root+=12;
        const nb=(()=>{let n=deg(nx-1);while(n>=root+7)n-=12;while(n<Math.max(24,root-5))n+=12;return n})(),up=k=>{let n=deg(d+k);while(n>root+12)n-=12;while(n<root)n+=12;return n},M={1:root,3:up(2),5:up(4),7:up(6),8:root+12,b:nb};
        const full=role===2?'1'+'~'.repeat(B-1):q;for(let i=0;i<B;i++){const c=full[i];if(!(c in M))continue;let n=1;while(i+n<B&&full[i+n]==='~')n++;put(0,at+i,n,[M[c]],i%4===0?0:BR()<.3?2:0)}}
      /* chords */
      {const s=role===3?cp2:cp,q=s[k%s.length];const line=role===2&&!/[1-4]/.test(q)?'X'+'~'.repeat(B-1):q;
        for(let i=0;i<B;i++){const c=line[i];if(!/[Xo1-4]/.test(c))continue;let n=1;while(i+n<B&&line[i+n]==='~')n++;const v=/[1-4]/.test(c)?[C[+c-1]!==undefined?C[+c-1]:C[0]+12]:C;put(1,at+i,n,v,c==='o'||role===0&&!solo?2:0)}}
      /* tune */
      if(o.tune&&st.ld!=='none'&&!(role===0&&!solo&&k<2)){const G=(p,n,w,lv)=>{const strong=p%8===0,CT=[0,2,4,7,9,-3,-5];let g=w;if(strong)g=CT.reduce((a,b)=>Math.abs(b-w)<Math.abs(a-w)?b:a,CT[0]);const base=deg(d+g,lift);put(2,at+p,n,[Math.max(60,base>90?base-12:base)],lv)};
        if(st.ld==='mel'){const P=k<2?TA:role===3?TB:[...TA.filter(q=>q[0]<B),...TB.filter(q=>q[0]>=B)],half=k%2;let L=P.filter(q=>q[0]>=half*B&&q[0]<half*B+B).map(q=>[q[0]-half*B,q[1],q[2]]);if(k===3){L=L.filter(q=>q[0]<B/2);L.push([B/2,B/2-2,0])}if(role===2)L=L.filter((_,i)=>i%2===0);for(const [p,n,w] of L)G(p,Math.min(n,B-p),w,p%4?2:0)}
        else if(st.ld==='riff'){if(role!==2||k%2)for(const [p,n,w] of riff){let g=key+12*lift+SC[w%7];if(k===3&&p>=B/2&&LR()<.4)g+=12;while(g>84)g-=12;put(2,at+p,n,[g],p%4?2:0)}}
        else if(st.ld==='arp'){const z=role===2?2:as;for(let i=0;i<B;i+=z){const j=i/z,n=C[aw[j%4]%C.length]+(Math.floor(j/4)%2?12:0)+12;put(2,at+i,1,[n>91?n-12:n],i%4?2:0)}}
        else if(st.ld==='bell'&&(o.tune===2||k%2||role===1))for(const [p,n,w] of bells[k])G(p,Math.min(n,B-p),w,2)}}
    return E};
  return{name:o.style,bpm,swing:st.sw,key,mode,scale:FWS[mode],kit,snd,fx:st.fx,len:LEN,ld:st.ld,quiet:calm,parts:o.whole?[0,1,2,3].map(sect):[sect(1)]}}
/* m: a simulator of its own; the song goes in it as the FM-1's editor would write it, and comes out as the FM-1 keeps songs */
const asker=m=>(cmd,a)=>{const q=[0x7D,0x46,0x4C,cmd,...a];new Uint8Array(m.memory.buffer).set(q,m.sim_req());const n=m.sim_ask(q.length);if(!n)throw new Error('refusé');const p=m.sim_rep();return[...new Uint8Array(m.memory.buffer).slice(p+5,p+n-1)]};
let SND=null,KITS=null;const txt=(r,i)=>{let s='';while(i<r.length&&r[i])s+=String.fromCharCode(r[i++]);return[s,i+1]};
function sounds(m){if(SND)return SND;const ask=asker(m),I=ask(1,[]);let [,i]=txt(I,0);const n=I[i];i+=5;const E=[];for(let k=0;k<n;k++){let t;[t,i]=txt(I,i);E.push(t)}SND={};
  E.forEach((e,k)=>{const r=ask(10,[k]);let j=2,t;for(let p=0;p<r[1];p++){[t,j]=txt(r,j);SND[t]=[k,p,e]}});ask(27,[3]);const d=ask(5,[0,63]);KITS=[];let j=9,t;[t,j]=txt(d,j);[t,j]=txt(d,j);while(j<d.length&&KITS.length<37){[t,j]=txt(d,j);KITS.push(t)}ask(27,[0]);return SND}
/* how much each sound is turned up or down as a bass, for chords, for a tune (measured) */
const LEVEL={"FAT BASS":[1,0,0],"FUNK BASS":[-5,0,0],"FM BASS":[-2,0,0],"HOUSE ORGN":[0,17,0],"M1 PIANO":[0,-17,0],"MIN7 STAB":[0,-16,0],"VOX PAD":[0,5,20],"PWM LEAD":[0,0,-2],"HORN STAB":[0,20,12],"SUB BASS":[-2,0,0],"ROUND BASS":[1,0,0],"RHODES":[0,-28,0],"DUB CHORD":[0,-10,1],"VIBES":[0,0,-2],"FM PLUCK":[0,0,-7],"SOUL OOH":[0,0,4],"MONO BASS":[2,0,0],"MIN STAB":[0,-15,0],"RAVE STAB":[0,-19,-10],"CLAV":[0,-2,0],"RESO PLUCK":[0,-7,0],"TRAP PLUCK":[0,0,-12],"BASS GTR":[-2,0,0],"80S POLY":[0,-28,0],"STRING STB":[0,-33,-37],"TALKBOX":[0,0,-7],"SAW PAD":[0,9,40],"ACID 303":[4,0,-9],"CZ RESO":[0,1,16],"SAW BASS":[1,0,0],"REESE":[-1,0,0],"ATMOS PAD":[0,3,0],"WARM PAD":[0,12,41],"WOOD BARS":[0,-3,0],"WOOD BLOCK":[0,0,8],"XYLOPHONE":[0,0,3],"SUPERSAW":[0,39,40],"808 DIRTY":[4,0,0],"HOOVER":[0,2,-4],"SYNC LEAD":[0,0,4],"CZ BASS":[-2,0,0],"ROBOT":[0,26,-5],"CZ LEAD":[0,0,-3],"SQR LEAD":[0,6,4],"GLASS PAD":[0,31,0],"808 BOOM":[1,0,0],"CZ PAD":[0,2,0],"FLUTE DUST":[0,0,4],"WOBBLE":[1,0,0],"DARK STR":[0,6,0],"808 SLIDE":[2,0,0],"CHIP CHORD":[0,-24,0],"GAME LEAD":[0,0,1],"NZ METAL":[0,-5,0],"NZ ARCADE":[0,0,19],"UP BASS":[-14,0,0],"DEEP BASS":[-28,0,0],"DUSTY PNO":[0,-26,0],"WURLI":[0,-19,0],"LOFI FLUTE":[0,0,0],"CHOIR AAH":[0,22,41],"TRAP BELL":[0,0,19],"MUSIC BOX":[0,0,18],"STR CLOUD":[0,-2,0],"GRAND PNO":[0,-27,-13],"NYLON PICK":[0,-17,-12],"CZ STRING":[0,11,0],"1BIT BEEP":[0,0,0],"G-FUNK LD":[0,0,-3],"PLUGG BASS":[-1,0,0],"PLUGG BELL":[0,0,-2],"GLOCKEN":[0,0,7],"CELESTA":[0,0,-2],"SHIMMER":[0,-3,0],"VIBE HAZE":[0,0,0],"PAN FLUTE":[0,0,-3],"LOFI KEYS":[0,-29,0],"KALIMBA":[0,0,-9],"WAVE LEAD":[0,0,2],"SINE PAD":[27,0,0],"GLASS BOWL":[0,0,16],"BOWED MTL":[0,27,23],"DX RHODES":[0,-12,0],"TANPURA":[27,0,0],"DRONE":[27,16,0],"CHAPEL":[0,-11,0],"BIG BELL":[0,0,35],"PHYS HARP":[0,-40,-41],"MUTED GTR":[0,11,0],"ENSEMBLE":[0,-10,8],"DIRTY B3":[0,16,0],"BRASS SECT":[0,0,-30],"SOUL ORGAN":[0,14,0],"TINE EP":[0,-3,0],"JAZZ ORGAN":[0,12,0],"NYLON GTR":[0,-8,-8],"GOSPEL":[0,11,0],"STEEL GTR":[0,-22,-19],"HARMONICA":[0,0,4],"REGGAE ORG":[0,39,0],"AFRO KEYS":[0,-21,0],"THUMB PNO":[0,0,-17],"ACCORDION":[0,-32,-37],"DRAWBARS":[0,-13,0],"STEEL DRUM":[0,0,-16],"KOTO":[0,0,-4],"SITAR":[0,0,-42],"SYN BRASS":[0,-34,0],"CZ BRASS":[0,-35,0],"POWER STAB":[0,-30,0],"ROCK ORGAN":[0,24,32],"FAT LEAD":[0,0,0],"BANJO":[0,11,25],"NES BASS":[-4,0,0],"GB BASS":[-3,0,0],"8BIT ARP":[0,-11,0],"HORN CLOUD":[0,0,22],"TUBE BELL":[0,0,17]};
function bake(m,s){const ask=asker(m),S=sounds(m),v14=v=>[(v+8192)&127,(v+8192)>>7],P=(t,id,v)=>ask(31,[t,id,...v14(v)]),G=(id,v)=>ask(3,[1,id,...v14(v)]),five=v=>[0,1,2,3,4].map(k=>Math.floor(v/2**(7*k))&127),turn=n=>{for(let i=0;i<n;i++){m.sim_frame();for(let k=0;k<6;k++)m.sim_audio()}};
  const [rev,dly,duck]=s.fx,out=[];for(const E of s.parts){m.sim_new();turn(4);
    s.snd.forEach((n,t)=>{const q=S[n]||S['RHODES'];ask(27,[t]);ask(8,[q[0],q[1]])});turn(3);
    for(let t=0;t<4;t++){P(t,29,s.len);P(t,30,2);P(t,25,s.key);P(t,26,s.scale)}
    s.snd.forEach((n,t)=>{if(s.ld!=='arp'||t<2)P(t,17,0);const gain=LEVEL[n]?LEVEL[n][t]:0;P(t,0,Math.max(40,Math.min(127,Math.round((t?t===2?88:86:100)+gain))));P(t,32,t===0?96:t===1?104:92);P(t,39,[0,-8,10][t]);P(t,36,[0,Math.round(rev*.7),rev][t]);P(t,35,[0,Math.round(dly*.35),dly][t])});
    P(3,0,104);ask(27,[3]);{const i=typeof s.kit==='number'?s.kit:Math.max(0,KITS.indexOf(s.kit));P(3,63,i)}
    G(0,s.bpm);G(1,s.swing);G(28,duck);G(4,s.bpm>100?6:1);G(5,50);
    E.trk.forEach((T,t)=>T.forEach((q,i)=>{let a=0;q.n.forEach((_,k)=>a|=q.l[k]<<2*k);ask(30,[t,i,q.n.length,...[0,1,2,3].map(k=>q.n[k]||0),q.t,0,100,a&127,a>>7,0])}));
    E.drum.forEach((q,i)=>{let a=0,b=0;for(let l=0;l<16;l++)if(q.on>>l&1){a+=q.l[l]*4**l;b+=q.r[l]*4**l}ask(33,[i,q.on&127,q.on>>7&127,q.on>>14&3,...five(a),...five(b)])});
    ask(27,[0]);turn(2);const L=ask(34,[]);let n=0;for(let i=0,k=2;i<L[1];i++,k+=11)if(L[k]===0)n=[0,1,2,3,4].reduce((v,j)=>v+L[k+1+j]*2**(7*j),0);const d=new Uint8Array(n);
    for(let o=0;o<n;o+=256){const c=Math.min(256,n-o),w=ask(35,[0,...five(o),c&127,c>>7]).slice(9);let at=o;for(let i=0;i<w.length;i+=8)for(let j=0;j<7&&i+1+j<w.length&&at<n;j++)d[at++]=w[i+1+j]|(w[i]>>j&1)<<7}out.push(d)}
  return out}
return{ALL,write,bake,sounds,kits:m=>(sounds(m),KITS)}})();
