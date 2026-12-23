// Habillage de la page de réglage (WiFiManager) : style, textes français,
// listes de villes, crédits. Tout est dans la montre : le téléphone n'a pas Internet.
#pragma once
#include "villes.h"

#define PROJET_MC "github.com/lexibook/Multicadrans"
#include "a_qr_notice.h"  // NOTICE_MC : la notice de cette version

const char PAGE_STYLE[] PROGMEM = R"HTML(<style>
:root{color-scheme:light;--encre:#161616;--papier:#f3f1ea;--fond:#fff;--trait:#b9b5a8;--vif:#b23f1c}
[data-theme=sombre]{color-scheme:dark;--encre:#efece2;--papier:#171714;--fond:#21211d;--trait:#4a4840;--vif:#f0794f}
html{background:var(--papier)}
body{margin:0;min-height:100vh;color:var(--encre);font:16px/1.45 system-ui,sans-serif;text-align:center;background:none}
body::before{content:"";position:fixed;inset:0;z-index:-1;background:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 200 420' fill='none' stroke='%23161616' stroke-width='3' opacity='.09'%3E%3Cpath d='M58 112V6h84v106M58 308v106h84V308'/%3E%3Crect x='22' y='112' width='156' height='196' rx='22'/%3E%3Crect x='42' y='140' width='116' height='140'/%3E%3Cpath d='M22 150h-8v26h8M22 244h-8v26h8M178 150h8v26h-8M178 244h8v26h-8'/%3E%3Cpath stroke-width='9' d='M56 178h16v52H56zM84 178v52M100 194v2M100 214v2M114 178h14v26h-14M128 204v26h-14M144 178v52'/%3E%3C/svg%3E") center 40px/min(86vw,380px) no-repeat}
[data-theme=sombre] body::before{filter:invert(1)}
.theme{position:absolute;top:20px;right:20px;width:44px;min-height:44px;margin:0;padding:9px;border-width:1px;color:var(--encre);background:var(--papier)}.theme svg{margin:0}
div,input,select{margin:0;padding:0}
.wrap{position:relative;box-sizing:border-box;display:block;width:100%;max-width:440px;margin:0 auto;padding:28px 20px 24px;text-align:left}
h1{font-size:30px;line-height:1.1;margin:0 0 4px;padding-right:56px;background:none}
h3{font-size:15px;font-weight:400;margin:0 0 24px}
h2{font-size:19px;margin:28px 0 8px;padding-top:14px;border-top:2px solid var(--encre)}
hr,.wrap>br,form>br{display:none}
label{display:block;margin:14px 0 4px;font-weight:600}
input,select,button{font-family:inherit}
input,select{width:100%;min-height:46px;padding:8px 12px;font-size:16px;color:var(--encre);background:var(--fond);border:1.5px solid var(--encre);border-radius:6px}
input[type=checkbox]{width:22px!important;height:22px;min-height:0;margin:0 12px 0 0;accent-color:var(--encre);vertical-align:middle}
.choix{display:flex;align-items:center;min-height:46px;border-bottom:1px solid var(--trait)}
.choix label{flex:1;margin:0;padding:10px 0;font-weight:400}
button{width:100%;min-height:50px;margin:12px 0 0;font-size:17px;font-weight:600;line-height:1.2;color:var(--papier);background:var(--encre);border:2px solid var(--encre);border-radius:6px;transition:none}
button.leger{color:var(--encre);background:var(--papier)}
:focus-visible{outline:3px solid var(--vif);outline-offset:2px}
a{color:inherit}a:hover{color:var(--vif)}
.msg{box-sizing:border-box;margin:18px 0 0;padding:12px 14px;background:var(--fond);border:1.5px solid var(--encre);border-radius:6px}
.reseau{display:flex;align-items:center;justify-content:space-between;padding:12px 0;border-bottom:1px solid var(--trait)}
.reseau a{font-weight:600;overflow-wrap:anywhere}
.autre{margin-top:8px}
.trouve{display:flex;flex-wrap:wrap;gap:8px;max-height:230px;overflow:auto;margin:8px 0}
.trouve:empty{display:none}
.trouve button{width:auto;min-height:44px;margin:0;padding:6px 12px;font-size:16px;font-weight:400;color:var(--encre);background:var(--fond)}
.champ2{margin-top:8px}
.barres{display:flex;align-items:flex-end;gap:6px;height:150px;margin:8px 0}
.barres div{flex:1;text-align:center;display:flex;flex-direction:column;justify-content:flex-end;height:100%;font-size:12px;line-height:1.3;min-width:0}
.barres i{display:block;background:var(--encre);min-height:2px;border-radius:2px 2px 0 0}
table{width:100%;border-collapse:collapse;text-align:left;font-size:15px}
td,th{padding:7px 4px;border-bottom:1px solid var(--trait)}td+td,th+th{text-align:right}
svg{display:block;width:100%;height:auto;margin:8px 0}
ol{margin:8px 0;padding-left:24px;text-align:left}li{margin:6px 0}
.bouton{box-sizing:border-box;display:block;padding:12px;margin:12px 0 0;font-size:17px;font-weight:600;text-align:center;text-decoration:none;color:var(--papier);background:var(--encre);border-radius:6px}
.bouton:hover{color:var(--papier)}
.aide{margin:6px 0 0;font-size:14px}
footer{margin-top:32px;padding-top:12px;border-top:1px solid var(--trait);font-size:14px}
footer b{display:block}footer span,footer a{display:block;overflow-wrap:anywhere}footer a{margin-top:6px}
</style>)HTML";

const char PAGE_SCRIPT[] PROGMEM = R"HTML(
var L=FR?{"Configure WiFi":"Choisir le Wi-Fi","Setup":"Villes et menu","Exit":"Terminer","Save":"Enregistrer","Back":"Retour","Refresh":"Chercher à nouveau","SSID":"Nom du réseau","Password":"Mot de passe","Show Password":"Afficher le mot de passe","No AP set":"Aucun réseau enregistré","Saved":"C'est enregistré. Touchez Retour puis Terminer : la montre vérifie les villes.","Saving Credentials":"La montre essaie ce réseau…","Trying to connect ESP to network.":"Regardez son écran : elle indique si la connexion a réussi.","If it fails reconnect to AP to try again":"Sinon, rejoignez Watchy AP et recommencez.","Exiting":"Terminé, vous pouvez fermer cette page.","No networks found. Refresh to scan again.":"Aucun réseau trouvé."}:{"Configure WiFi":"Choose Wi-Fi","Setup":"Cities and menu","Exit":"Done","Saved":"Saved. Tap Back, then Done: the watch will check the cities.","SSID":"Network name"};
function t(f,e){return FR?f:e}
var R=document.documentElement,TH;try{TH=localStorage.theme}catch(e){}
function theme(x){R.dataset.theme=x;try{localStorage.theme=x}catch(e){}}
R.dataset.theme=TH||(matchMedia("(prefers-color-scheme:dark)").matches?"sombre":"clair");
function dec(u){if(u==-9999)u=60;var a=Math.abs(u);return(u<0?"−":"+")+(a/60|0)+(a%60?":"+a%60:"")}
function nu(s){return s.normalize("NFD").replace(/[\u0300-\u036f]/g,"").toLowerCase().replace(/[^a-z0-9]+/g," ").trim()}
function filtre(q){var m=q.match(/^(?:utc|gmt)?\s*([+\-−])?\s*(\d{1,2})(?:[:h](\d{2})|[.,](\d+))?$/i);
if(m){var d=(+m[2]*60+(m[3]?+m[3]:m[4]?Math.round(("0."+m[4])*60):0))*(m[1]&&m[1]!="+"?-1:1);return function(v){return(v[1]==-9999?60:v[1])==d}}
var n=nu(q);return function(v){return n&&(" "+nu(v[0])).indexOf(" "+n)>=0}}
function el(n,c,x){var e=document.createElement(n);if(c)e.className=c;if(x||x===0)e.textContent=x;return e}
addEventListener("DOMContentLoaded",function(){
var d=document,w=d.querySelector(".wrap"),q=function(s){return [].slice.call(d.querySelectorAll(s))};
d.documentElement.lang=t("fr","en");d.title="Multicadrans";
var m=q(".msg")[0],r=m&&m.textContent.match(/onnected to (.*?)(with IP|Authentication|AP not|Could not|$)/);
if(r)m.textContent=t("Réseau enregistré : ","Saved network: ")+r[1];
var k=d.createTreeWalker(w,4),n;while(n=k.nextNode()){var s=n.nodeValue.trim();if(L[s])n.nodeValue=L[s]}
var h=q("h1")[0];if(!h){h=el("h1");w.insertBefore(h,w.firstChild)}
var p=location.pathname;h.textContent=p=="/wifi"?t("Choisir le Wi-Fi","Choose Wi-Fi"):p=="/param"?t("Villes et menu","Cities and menu"):p=="/journal"?t("Pas, nuits et journal","Steps, sleep and log"):"Multicadrans";
if(q("h3")[0])q("h3")[0].textContent=t("Réglages de la montre Watchy","Watchy settings");
q("button").forEach(function(b){if(b.type!="submit"||/^(Terminer|Done|Retour|Back|Chercher|Refresh)/.test(b.textContent))b.className="leger"});
q("a[data-ssid]").forEach(function(a){a.parentNode.className="reseau"});
q("input[type=checkbox]").forEach(function(c){var b=c.nextElementSibling,x=el("div","choix");if(!b||b.tagName!="LABEL")return;c.parentNode.insertBefore(x,c);x.appendChild(c);x.appendChild(b)});
var T=el("button","theme");T.type="button";w.appendChild(T);
function icone(){var s=R.dataset.theme=="sombre";T.title=s?t("Mode clair","Light mode"):t("Mode sombre","Dark mode");T.setAttribute("aria-label",T.title);
T.innerHTML='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">'+(s?'<path d="M20 14.5A8.5 8.5 0 0 1 9.5 4a8.5 8.5 0 1 0 10.5 10.5z"/>':'<circle cx="12" cy="12" r="4.5"/><path d="M12 2v2.5M12 19.5V22M2 12h2.5M19.5 12H22M4.9 4.9l1.8 1.8M17.3 17.3l1.8 1.8M4.9 19.1l1.8-1.8M17.3 6.7l1.8-1.8"/>')+"</svg>"}
T.onclick=function(){theme(R.dataset.theme=="sombre"?"clair":"sombre");icone()};icone();
for(var i=1;i<6;i++){var c=d.getElementById("v"+i);if(c)ville(c,i)}
function ville(c,i){
var s=el("select"),g,u,o,vu=0;s.id="s"+i;s.add(new Option(i==1?t("Choisir une ville","Choose a city"):t("Aucune","None"),""));
s.add(new Option(t("Autre ville…","Other city…"),"?"));
V.forEach(function(v){if(v[1]!==u){u=v[1];g=el("optgroup");g.label=u==-9999?"France":"UTC"+dec(u);s.appendChild(g)}
o=new Option(v[0]+" ("+dec(u)+")",v[0]);if(v[0]==c.value){o.selected=true;vu=1}g.appendChild(o)});
var z=el("div","autre"),b=d.querySelector("label[for=v"+i+"]");
var r=el("input","champ2"),l=el("div","trouve");r.type="search";r.placeholder=t("Chercher : tokyo, +9, −3:30","Search: tokyo, +9, −3:30");r.setAttribute("aria-label",t("Chercher une ville ou un décalage UTC","Search a city or a UTC offset"));r.autocomplete="off";
function prendre(n,connue){s.value=connue?n:"?";c.value=n;z.hidden=connue;r.value="";l.textContent=""}
r.oninput=function(){var q=r.value.trim();l.textContent="";if(!q)return;var f=filtre(q),nb=0;V.forEach(function(v){if(!f(v))return;nb++;var b=el("button",0,v[0]+" ("+dec(v[1])+")");b.type="button";b.onclick=function(){prendre(v[0],true)};l.appendChild(b)});
if(!nb){var b=el("button",0,t("Autre ville : ","Other city: ")+q);b.type="button";b.onclick=function(){prendre(q,false)};l.appendChild(b)}};
r.onkeydown=function(e){if(e.key=="Enter"){e.preventDefault();if(l.firstChild)l.firstChild.click()}};
c.parentNode.insertBefore(s,c);c.parentNode.insertBefore(r,c);c.parentNode.insertBefore(l,c);c.parentNode.insertBefore(z,c);z.appendChild(c);
z.appendChild(el("p","aide",t("Nom exact avec ses tirets, ou code postal français. Pour l'étranger, ajoutez le pays : Séville, ES","Exact name, plus the country code: Seville, ES")));
if(i==1){var av=el("p","aide",t("Entre parenthèses : l'écart avec l'heure universelle (UTC), en hiver.","In brackets: standard-time offset from UTC."));b.parentNode.insertBefore(av,b)}
if(b)b.htmlFor=s.id;if(c.value&&!vu)s.value="?";z.hidden=s.value!="?";c.setAttribute("aria-label",t("Autre ville","Other city"));
s.onchange=function(){z.hidden=s.value!="?";c.value=s.value=="?"?"":s.value;if(!z.hidden)c.focus()}}
var f=el("footer");f.appendChild(el("b",0,"Multicadrans "+VER));f.appendChild(el("span",0,"lexibook + Claude"));
var n=el("a",0,t("Mode d'emploi "+VER,"User manual "+VER+" (French)"));n.href="https://"+NOTICE;n.target="_blank";f.appendChild(n);
var a=el("a",0,GIT);a.href="https://"+GIT;f.appendChild(a);w.appendChild(f)});
</script>)HTML";

// Dessine les pas, les nuits, l'utilisation et la batterie à partir de /journal.csv.
// MA : courants typiques d'une Watchy éveillée, en mA. Ce ne sont pas des mesures.
const char PAGE_JOURNAL[] PROGMEM = R"HTML(
var J=document.getElementById("j"),JOURS=t("dim lun mar mer jeu ven sam","Sun Mon Tue Wed Thu Fri Sat").split(" "),
MODES=[["face_s",t("Cadran","Watch face"),45],["menu_s",t("Menus et outils","Menus and tools"),45],["stopwatch_s",t("Chronomètre","Stopwatch"),45],["timer_s",t("Minuteur","Timer"),45],["night_s",t("Suivi du sommeil","Sleep tracking"),45],["wifi_s",t("Wi-Fi et météo","Wi-Fi and weather"),130],["portal_s",t("Cette page","This page"),130],["alarm_s",t("Sonnerie","Alarm"),90]],VEILLE=0.03;
function aj(n,c,x){var e=el(n,c,x);J.appendChild(e);return e}
function hm(m){return(m/60|0)+" h "+("0"+m%60).slice(-2)}
function sec(s){return s<60?Math.round(s)+" s":s<3600?Math.round(s/60)+" min":hm(Math.round(s/60))}
function barres(l){var m=Math.max.apply(0,l.map(function(x){return x[1]}))||1,b=aj("div","barres");l.forEach(function(x){var d=el("div");d.appendChild(el("span",0,x[2]));var i=el("i");i.style.height=Math.round(x[1]/m*100)+"px";d.appendChild(i);d.appendChild(el("span",0,x[0]));b.appendChild(d)})}
function tableau(l){var T=aj("table");l.forEach(function(r,i){var tr=el("tr");r.forEach(function(c){tr.appendChild(el(i?"td":"th",0,c))});T.appendChild(tr)})}
function poste(u,x,c){var f=aj("form");f.method="post";f.action=u;var b=el("button",c,x);f.appendChild(b);return b}
function lireCsv(x){var l=x.trim().split(/\r?\n/),k=l.shift().split(";");return l.map(function(a){var o={};a.split(";").forEach(function(v,i){o[k[i]]=v});return o})}
function montrer(R){
var S=R.slice(-7);
aj("h2",0,t("Pas des 7 derniers jours","Steps, last 7 days"));
if(S.length)barres(S.map(function(r){var d=new Date(r.date+"T12:00");return[JOURS[d.getDay()]+" "+d.getDate(),+r.steps,r.steps]}));
aj("p","aide",R.length<2?t("L'historique se remplit à partir d'aujourd'hui.","History builds up from today."):t("Le dernier jour est en cours.","The last day is still running."));
aj("h2",0,t("7 dernières nuits","Last 7 nights"));
if(NUITS.length){barres(NUITS.slice().reverse().map(function(n){return[("0"+n[0]).slice(-2)+"/"+("0"+n[1]).slice(-2),n[2],(n[2]/60|0)+"h"+("0"+n[2]%60).slice(-2)]}));
tableau([[t("Nuit","Night"),t("Dormi","Slept"),t("Réveils","Wake-ups"),t("Qualité","Quality")]].concat(NUITS.map(function(n){return[("0"+n[0]).slice(-2)+"/"+("0"+n[1]).slice(-2),hm(n[2]),n[4],n[3]+"/100"]})))
}else aj("p","aide",t("Aucune nuit : lancez Sommeil au coucher.","No night yet: start Sleep at bedtime."));
aj("p","aide",t("Estimé par les mouvements du poignet : ce n'est pas un appareil médical.","Estimated from wrist movement: not a medical device."));
aj("h2",0,t("Utilisation et batterie","Usage and battery"));
var U=S.filter(function(r){return r.face_s!==""}),mv=[],k,h;
S.forEach(function(r,i){for(h=0;h<24;h++){k=+r["mv_"+("0"+h).slice(-2)];if(k)mv.push([i*24+h,k])}});
if(!U.length)aj("p",0,t("Journal coupé. Pour l'activer, sur la montre : Réglages, Journal.","The log is off. Turn it on from the watch: Settings, Usage log."));
else{
if(!ACTIF)aj("p","aide",t("Le journal est coupé en ce moment.","The log is currently off."));
var eveil=0,tot=0,L=MODES.map(function(m){var s=0;U.forEach(function(r){s+=+r[m[0]]});eveil+=s;tot+=s*m[2];return[m[1],s,s*m[2]]}),v=Math.max(0,mv.length*3600-eveil);
L.push([t("Veille","Standby"),v,v*VEILLE]);tot+=v*VEILLE;
tableau([[t("Mode","Mode"),t("Durée","Time"),t("Part estimée","Estimated share")]].concat(L.filter(function(x){return x[1]>0}).sort(function(a,b){return b[2]-a[2]}).map(function(x){return[x[0],sec(x[1]),(tot?x[2]/tot*100:0).toFixed(x[2]/tot<.1?1:0).replace(".",t(",","."))+" %"]})));
aj("p","aide",t("Durées mesurées. La part de la batterie est une estimation : la montre ne mesure pas le courant.","Times are measured. The battery share is an estimate: the watch cannot measure current."));
var n=function(c){var s=0;U.forEach(function(r){s+=+r[c]});return s};
aj("p","aide",t("Sorties de veille ","Wakes from standby ")+n("wakes")+" · "+t("appuis ","presses ")+n("presses")+" · "+t("écrans ","screens ")+n("screens")+" · Wi-Fi "+n("wifi_ok")+" ok, "+n("wifi_fail")+t(" échecs"," failed"));
if(mv.length>1){var a=mv[0],z=mv[mv.length-1],lo=Math.min.apply(0,mv.map(function(p){return p[1]}))-20,hi=Math.max.apply(0,mv.map(function(p){return p[1]}))+20,V2=function(x){return(x/1000).toFixed(2).replace(".",t(",","."))+" V"};
var d=mv.map(function(p){return((p[0]-a[0])/(z[0]-a[0])*396+2).toFixed(1)+","+((hi-p[1])/(hi-lo)*116+2).toFixed(1)}).join(" ");
var g=el("div");g.innerHTML='<svg viewBox="0 0 400 120" role="img"><path d="M0 119H400" stroke="var(--trait)"/><polyline fill="none" stroke="var(--encre)" stroke-width="2.5" points="'+d+'"/></svg>';J.appendChild(g);
aj("p","aide",t("Batterie : ","Battery: ")+V2(a[1])+" → "+V2(z[1])+t(" en "," in ")+(z[0]-a[0])+" h")}}
aj("h2",0,t("Enregistrer mes données","Save my data"));
var o=aj("ol");[t("Touchez « Télécharger » : un fichier multicadrans.csv arrive sur le téléphone.","Tap Download: a multicadrans.csv file is saved on your phone."),t("Vérifiez qu'il est bien dans vos téléchargements.","Check that it is in your downloads."),t("Revenez ici et touchez « J'ai bien le fichier ».","Come back here and tap I have the file.")].forEach(function(x){o.appendChild(el("li",0,x))});
if(PLEIN)aj("p","msg",t("La mémoire est presque pleine : enregistrez vos données pour faire de la place.","Memory is almost full: save your data to make room."));
var b=aj("a","bouton",t("Télécharger","Download"));b.href="/journal.csv";b.setAttribute("download","multicadrans.csv");
aj("p","aide",t("Rien ne se passe ? Ouvrez 192.168.4.1 dans Chrome ou Safari, en restant sur le Wi-Fi de la montre.","Nothing happens? Open 192.168.4.1 in Chrome or Safari while staying on the watch's Wi-Fi."));
poste("/journal/ok",t("J'ai bien le fichier","I have the file"),"leger");
aj("p","aide",(PRIS?t("Dernier enregistrement confirmé : jusqu'au ","Last confirmed save: up to ")+new Date(PRIS*864e5).toLocaleDateString(t("fr","en"),{timeZone:"UTC"})+". ":"")+t("La montre garde tout : elle n'efface le plus ancien mois que si la place manque et que vous l'avez enregistré.","The watch keeps everything: the oldest month is only erased if space runs out and you have saved it."));
var e=poste("/journal/effacer",t("Effacer le journal","Erase the log"),"leger"),sur=0;e.onclick=function(x){if(!sur){x.preventDefault();sur=1;e.textContent=t("Toucher encore pour tout effacer","Tap again to erase everything")}};
var q=poste("/",t("Retour","Back"),"leger");q.form.method="get"}
fetch("/journal.csv?mois=2").then(function(r){return r.text()}).then(function(x){montrer(lireCsv(x))}).catch(function(){aj("p","msg",t("Lecture impossible. Rechargez la page.","Could not read the log. Reload the page."))});
</script></body></html>)HTML";

String pageTete() {
  String r;
  r.reserve(sizeof PAGE_STYLE + sizeof PAGE_SCRIPT + NB_GRANDES * 30);
  r += FPSTR(PAGE_STYLE);
  r += T("<script>var FR=1", "<script>var FR=0");
  r += ",VER=\"" VERSION_MC "\",GIT=\"" PROJET_MC "\",NOTICE=\"" NOTICE_MC "\",V=[";
  for (const GrandeVille &v : GRANDES_VILLES) {
    r += "[\"";
    r += v.nom;
    r += "\",";
    r += v.utc;
    r += "],";
  }
  r += "];";
  r += FPSTR(PAGE_SCRIPT);
  return r;
}

// QR code de https://github.com/lexibook/Multicadrans : un bit par carré, une ligne par nombre
const int QR_COTE = 29;
const uint32_t QR_PROJET[QR_COTE] = {
  0x1fc4397f, 0x10402a41, 0x175ae75d, 0x175e7a5d, 0x1746765d, 0x10531341, 0x1fd5557f, 0x105600, 0x149998c5, 0x18fbb895, 0x17d89d66, 0x3349701, 0x10d18c48, 0x18dbd627, 0x11e8c6cd, 0xdc5e04, 0x10717ce7, 0x1ccb9022, 0x130dea63, 0x1551418, 0xbf4ffd3, 0x1713bd00, 0x1151917f, 0x11d3a41, 0xbfb2a5d, 0x173b9c5d, 0x1922eb5d, 0x3951641, 0x1310eb7f};
