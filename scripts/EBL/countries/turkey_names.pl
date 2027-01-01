# Given names for turkey_split.pl, in ASCII lower case (ç -> c,
# ı -> i, ş -> s, ...).  %FEMALE and %MALE win over WBF votes.
# %BOTH names decide nothing: the next given name does, else '?'.
# A name in no list and without WBF votes is taken as male; the
# lists were made from all such names in the 2025 list.

use utf8;

our %FEMALE = map { $_ => 1 } qw(
  ahu alev arzu banu belma eda esen feryal gulnur nuran saziye seden
  selin tuba
  acelya ada adele agatha ahsen aida ajla akile alara aleyna alevgul
  alexandra alhale alime aliza alka alya amanda amal amine anastasia
  andigoni anette anges anjel ann antonnia arife ariela arjin arpi
  asafe asena asiye asmin asrin astrid asude aybala aybike aybuke
  ayda aydan aydeniz aygul aygun aynaz aynur ayris aysem aysehan
  aysenur aysil aysim aysin aysu aytan ayten aytul ayyuce ayzin ayzit
  azime azra bahar bahriye bahtinur bahtisen barbara beatris beatrix
  bedriye begum begumsu behice beki belgin belkis bella benan bengu
  bengisu bengusu bercem bergun berika berin beril berfin berra berta
  beste beti betigul betty beyhan beyza beyzanur bikem binnaz binnur
  bingul birce birgul birim biricik birnur birsel birsen brita burcin
  cansen canset cansin cansu catherine cavidan cavide ceki celile
  cemile cemre cennet cevahir cevda ceylan ceylin ceyiz charlotte
  christa christiane chrysi cicek cilem claudia corina dalia damla
  damlanur dana danuta defne delya demet denca derin derya dessy dewi
  dezi diana didem diden dila dilan dilara dilay dilbeste dilber dilem
  dilruba dilsad dilsah dilvin doli dolli dondu done dorit dorota
  dorothea dranganka dudu duriye ebrar ecenaz ecrin edanur edit
  efsun efterpi efthalia egenaz ela elcin elena eleni elif elifcan
  elife elifnur elifsu elisa elisabeth eliz elizabeth ellen elnara
  elsya elwindra emel emelgun eminegul enkhtuya ergul erika esengul
  esim esma esmanur esme esther esterya esti estrea ethel evgenia evin
  evlin ewa eysan ezelgul fahriye faile farah farida faruka fatima
  fatmanur fatos fazila fedva fehamet fehime fera feraset feray ferah
  ferhunde ferial feride ferzan feyha feyza feyzan fifi fikriye
  firdevs fisun fitnat flora fortina fortune francesca franka
  fransiska fulya fulyan gabi gabnele gabriela gabriella gaby galena
  galiye gamze gertrud gianna gila gilda gilriz gitte gokce gokcen
  goknur goksenin goksin goksu gonul gozde gozden gracy greta gulay
  gulbanu gulcan gulce gulcin guldal guldehan gulder gulen gulfem
  gulfer gulferah gulfet gulin gulistan guliz gullu gulnese gulperi
  gulriz gulsah gulsahra gulsel gulseli gulsen gulser gulseren
  gulsevil gulsum gulsun gulten gulumser gulveren gulver gulyesim
  gulzar gunel guniz gunsel gunseli guzin gwen gyonkine hadiye hafize
  hala halenur halime hamdiye hamidiye hamiyet hande hanife hare
  harika haroula hasene hasret hatun havva hayal hayat hayriye hazal
  hediye heidi helen helena hesna heves hicret hilal huda humeyra
  hurrem huriye hurriyet husne husniye ida iffet iglem ikbal ikra ilayda
  ilgim ilke ilkin ilkiz ilknur imge incila inese ingeborg ingrid
  irene iris irmak irmgard irmtraud isabel isin isinsu ivet ivna
  izem jacqueline jadwiga jana janet janin jannie jilda jinet jiyan
  joanna joelle joice jovanka jovanna joyce juanita juliet kader
  kadriye kamer kaniye kardelen karen karin karmela karolina
  katarzyna katrin kayra kevser kezban kirsten kivilcim kiymet kler
  konca konstantina kristina kubra kumru lalezar lara lebibe lelani
  lerzan leya leybe leziz liana lidya lili linda linnea liza lizet
  lorna lucienne luna lusi lusje macide mahbube mahinur mahmure
  mahpeyker maide maissa makbule manisak manolya marcella mareille
  margarita margit margreet mari maria marie marina marlene martine
  maryam maryan maureen maxine may maya mebrure mehlika mehtap melahat
  melda melek meliha melisa memnune mensure merve meryem meserret
  mesrure mevhibe meziyet michaela michelle mihaela mihri mihriban
  milana milema mina minnet miray mirey mirna mirsini miryam misra
  molly mona monica monika mouma muazzez mubeccel mubeyra mufide
  muhlise muhsine muhubbel mujde mujgan mukadder mukerrem mualla muna
  munevver munire munise murufe murvet musbire muserref muyesser
  muzehher naciye nadire nafiye nagehan nahide nahit naile naime
  nalan narin natalia nayla naz nazan nazen nazife nazire nazli
  nebahat nebiya necibe necmiye neda nedret nefise nefne nehir nehrin
  nejla nelhan nemika nergis nergiz neriman nesrin neside neslisah
  neval neyire neyra nezahat nezahet neziha nezihe nicole nidasu
  nigar nilay nilsu nilya nimla nirva nisa nitsa nufer nuhan nunung
  nural nurbeyaz nurcan nurdan nurgul nurgun nurhayat nuriye nursena
  nurseren nursun ojeni oksan oylun oyku oykum orit orkide ozde ozgu
  ozgul ozlen ongul ovul paola patricia pavla pearly perihan peride
  pervin petek peyker rabia rabie rabiya raffaella raha rahel rahime
  rahmiye raife rajaa rania rasel raziye rebeka refiye remziye renate
  rengin renu reyna riantini rietje rinet rita roslyn roza rozerin
  rozi rucan ruken rukiye rukzan rula ruveyde ruya ruyam saadet
  sabahat sabine sacide sadan sadiye saduman safiye sahar sahinaz
  sahizar sahla sahnaz saibe saime sakine salma salme saliha samia
  samime saniye sarah sare sati sebile sehnaz sehriban sekernaz
  selcen selda selena selina selva selver selvet semiha senay senem
  sengul seniha senihe sennur sera seray serife sermin serpil serra
  sevgi seval sevhan sevtap seyma sezen sezgi seza sia sidika sila
  silvia sima simay simin simonetta simuzer sinyora sirin sitare
  sizen soline songul stella steliana sude sudenaz suheyla sukran
  sukruye sulbiye sulhiye sultan sumeyra sumru sundus susanne sylvia
  syarifah talia talya tamara tansu tatiana terez teksin tevhide
  thalia therese tiraje tomris trudl tulun tuley turkan turksel ulker
  ulkem ulku ulfet ulviye ulya umay ummehan ummu uschi ute vahide
  vanessa vasanti vasfiye vasiliki vedia verda veronica vesile
  veuetsiova viki viktoriia viktorya vivyan vjollca wafa waltraud
  wedad wilhelmine yagmur yaprak yaren yasemen yasmin yeliz yesare
  yesire yevda yolanda youmna yudum yunita yurdagul yurdanur yvonne
  zahide zara zelda zeliha zennure zeren zernisan zernur zekiye
  ziyanur zubeyde zuleyha zulal zumrut
);

our %MALE = map { $_ => 1 } qw(
  umit
  adrians aleksandrs arnis aytug birdal egemen erden eren ertugrul
  gultekin kaya markuss rainers tomass zana
);

our %BOTH = map { $_ => 1 } qw(
  an ant armagan askin ayhun bg bilgi caglayan candan char chris
  conny de deniz ege ekin evrim feri ferhan gokay gun gunay gunes
  ilkay imran isik iz jan kim leslie merih nesil nimet nural nurhan
  olcay ozden ozen ozgun po renan rezan ruhan seckin servet seyhan
  sim sohret suhan sunay tumay tuna tunay tura tutku umran
);

1;
