#pragma once
#include <Arduino.h>

// Visual do redesign: escuro, minimalista, verde-menta (#3DDC84) como unica cor de destaque.
static const char CSS[] PROGMEM = R"CSS(
:root{--bg:#0B0C0E;--sf:#131519;--ln:#1C1F24;--ln2:#22252B;--bd:#2C3038;--tx:#ECEDEF;--mu:#8B9099;--ac:#3DDC84;--am:#F5A524}
*{box-sizing:border-box}html{color-scheme:dark}
body{margin:0;background:var(--bg);color:var(--tx);font:14px/1.45 Inter,system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
.mono{font-family:'JetBrains Mono',ui-monospace,Menlo,monospace}
.wrap{max-width:1200px;margin:0 auto;padding:32px 24px 48px;display:flex;flex-direction:column;gap:24px}
a{color:var(--tx);text-decoration:none}a:hover{color:#fff}
h1{margin:0;font-size:18px;font-weight:600;letter-spacing:-.01em}h2{margin:0;font-size:15px;font-weight:600}
.muted{color:var(--mu)}.ac{color:var(--ac)}
.card{background:var(--sf);border:1px solid var(--ln);border-radius:14px;padding:20px;display:flex;flex-direction:column;gap:14px;min-width:0}
.row{display:flex;flex-wrap:wrap;gap:12px}.grow{flex:999 1 560px}.side{flex:1 1 300px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:12px}
.stat .v{font-family:'JetBrains Mono',ui-monospace,monospace;font-size:32px;font-weight:500;letter-spacing:-.02em}
.stat .l,.stat .s{font-size:13px;color:var(--mu)}.stat .s{font-size:12px}
header{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:16px}
.brand{display:flex;align-items:center;gap:14px}
.logo{width:44px;height:44px;border-radius:12px;background:var(--sf);border:1px solid var(--ln2);display:flex;align-items:center;justify-content:center}
.pill{display:inline-flex;align-items:center;gap:8px;padding:6px 12px;border-radius:999px;border:1px solid var(--ln2);background:var(--sf);font-size:13px;font-weight:500}
.pill i{width:8px;height:8px;border-radius:50%;background:currentColor}
button,.btn{min-height:44px;padding:0 18px;border-radius:10px;border:1px solid var(--bd);background:transparent;color:var(--tx);font:500 14px Inter,system-ui,sans-serif;cursor:pointer;display:inline-flex;align-items:center;justify-content:center}
button.pri{background:var(--tx);color:var(--bg);font-weight:600;border-color:var(--tx)}
button.warn{color:var(--am);border-color:#5a4318}
button:hover{border-color:#4a505a}
nav{display:flex;flex-wrap:wrap;gap:4px;border-bottom:1px solid var(--ln)}
nav button{min-height:auto;border:0;border-radius:0;padding:12px 14px;color:var(--mu);border-bottom:2px solid transparent;margin-bottom:-1px}
nav button.on{color:var(--tx);border-bottom-color:var(--ac)}
.chart{height:180px;display:flex;align-items:flex-end;gap:4px}
.chart div{flex:1;background:var(--bd);border-radius:3px;display:flex;flex-direction:column;justify-content:flex-end;overflow:hidden;min-height:2px}
.chart b{display:block;background:var(--ac)}
.axis{display:flex;justify-content:space-between;font:11px 'JetBrains Mono',monospace;color:var(--mu)}
.legend{display:flex;gap:16px;font-size:12px;color:var(--mu)}.legend span{display:inline-flex;align-items:center;gap:6px}.legend i{width:10px;height:10px;border-radius:3px}
.track{height:4px;background:var(--ln);border-radius:2px}.track b{display:block;height:4px;background:var(--ac);border-radius:2px}
.kv{display:flex;justify-content:space-between;gap:12px;font-size:13px}.kv span:last-child{font-family:'JetBrains Mono',monospace;font-size:12px;text-align:right}
.tbl{overflow-x:auto}table{width:100%;border-collapse:collapse;font-size:13px;min-width:640px}
th{font-weight:500;color:var(--mu);text-align:left;padding:8px 0;border-bottom:1px solid var(--ln2)}
td{padding:10px 12px 10px 0;border-bottom:1px solid var(--ln);word-break:break-all}td.d{font:12px 'JetBrains Mono',monospace}
label{display:block;font-size:13px;color:var(--mu);margin:4px 0}
input,textarea{width:100%;padding:11px 12px;border-radius:10px;border:1px solid var(--bd);background:var(--bg);color:var(--tx);font:14px Inter,system-ui,sans-serif}
textarea{font:12px/1.5 'JetBrains Mono',monospace;min-height:300px}
input:focus,textarea:focus{outline:2px solid var(--ac);outline-offset:-1px}
.net{display:flex;justify-content:space-between;padding:12px;border-radius:10px;border:1px solid var(--ln);cursor:pointer;background:var(--bg);color:var(--tx);width:100%;min-height:44px}
.net:hover{border-color:var(--bd)}
footer{display:flex;flex-wrap:wrap;justify-content:space-between;gap:8px;font-size:12px;color:var(--mu);padding-top:8px;border-top:1px solid var(--ln)}
footer a{color:var(--tx)}
.nm{min-height:32px;padding:0 8px;margin-left:-8px;border:1px dashed transparent;border-radius:8px;font:500 13px Inter,system-ui,sans-serif;color:var(--tx);text-align:left}
.nm:hover{border-color:var(--bd)}.nm.no{color:var(--mu);font-weight:400}
.gh{display:inline-flex;align-items:center;gap:8px;min-height:44px;padding:0 14px;border-radius:10px;border:1px solid var(--bd);font:500 13px 'JetBrains Mono',ui-monospace,monospace;color:var(--tx)}
.gh:hover{border-color:#4a505a;color:#fff}
select{width:100%;min-height:44px;padding:0 12px;border-radius:10px;border:1px solid var(--bd);background:var(--bg);color:var(--tx);font:14px Inter,system-ui,sans-serif}
.mdls{display:grid;grid-template-columns:repeat(auto-fill,minmax(92px,1fr));gap:8px}
.mdl{flex-direction:column;gap:6px;padding:10px 6px;min-height:auto;font-size:12px;color:var(--mu)}
.mdl.on{border-color:var(--ac);color:var(--tx)}
canvas.px{image-rendering:pixelated;display:block}
.lang{width:auto;min-height:36px;font-size:13px}
)CSS";

#define FAVICON "<link rel=icon type=\"image/svg+xml\" href=\"data:image/svg+xml,%3Csvg%20xmlns='http://www.w3.org/2000/svg'%20viewBox='0%200%2016%2014'%20shape-rendering='crispEdges'%3E%3Cpath%20fill='%233DDC84'%20d='M2%200h2v1h-2zM12%200h2v1h-2zM1%201h4v1h-4zM11%201h4v1h-4zM1%202h14v1h-14zM0%203h16v1h-16zM0%204h4v1h-4zM6%204h4v1h-4zM12%204h4v1h-4zM0%205h4v1h-4zM6%205h4v1h-4zM12%205h4v1h-4zM0%206h16v1h-16zM0%207h16v1h-16zM1%208h5v1h-5zM7%208h2v1h-2zM10%208h5v1h-5zM1%209h6v1h-6zM9%209h6v1h-6zM2%2010h12v1h-12zM3%2011h10v1h-10zM5%2012h6v1h-6zM7%2013h2v1h-2z'/%3E%3Cpath%20fill='%23050607'%20d='M4%204h1v1h-1zM10%204h1v1h-1zM4%205h2v1h-2zM10%205h2v1h-2zM6%208h1v1h-1zM9%208h1v1h-1zM7%209h2v1h-2z'/%3E%3Cpath%20fill='%23ECEDEF'%20d='M5%204h1v1h-1zM11%204h1v1h-1z'/%3E%3C/svg%3E\">"
#define FONTS_LINK "<link rel=preconnect href=https://fonts.googleapis.com><link rel=stylesheet href=\"https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&family=JetBrains+Mono:wght@400;500&display=swap\">"
#define LOGO_SVG "<svg width=28 height=25 viewBox=\"0 0 16 14\" shape-rendering=crispEdges aria-hidden=true><path fill=\"#3DDC84\" d=\"M2 0h2v1h-2zM12 0h2v1h-2zM1 1h4v1h-4zM11 1h4v1h-4zM1 2h14v1h-14zM0 3h16v1h-16zM0 4h4v1h-4zM6 4h4v1h-4zM12 4h4v1h-4zM0 5h4v1h-4zM6 5h4v1h-4zM12 5h4v1h-4zM0 6h16v1h-16zM0 7h16v1h-16zM1 8h5v1h-5zM7 8h2v1h-2zM10 8h5v1h-5zM1 9h6v1h-6zM9 9h6v1h-6zM2 10h12v1h-12zM3 11h10v1h-10zM5 12h6v1h-6zM7 13h2v1h-2z\"/><path fill=\"#050607\" d=\"M4 4h1v1h-1zM10 4h1v1h-1zM4 5h2v1h-2zM10 5h2v1h-2zM6 8h1v1h-1zM9 8h1v1h-1zM7 9h2v1h-2z\"/><path fill=\"#ECEDEF\" d=\"M5 4h1v1h-1zM11 4h1v1h-1z\"/></svg>"
#define GH_SVG "<svg width=16 height=16 viewBox=\"0 0 16 16\" fill=currentColor aria-hidden=true><path d=\"M8 0C3.58 0 0 3.58 0 8c0 3.54 2.29 6.53 5.47 7.59.4.07.55-.17.55-.38 0-.19-.01-.82-.01-1.49-2.01.37-2.53-.49-2.69-.94-.09-.23-.48-.94-.82-1.13-.28-.15-.68-.52-.01-.53.63-.01 1.08.58 1.23.82.72 1.21 1.87.87 2.33.66.07-.52.28-.87.51-1.07-1.78-.2-3.64-.89-3.64-3.95 0-.87.31-1.59.82-2.15-.08-.2-.36-1.02.08-2.12 0 0 .67-.21 2.2.82.64-.18 1.32-.27 2-.27.68 0 1.36.09 2 .27 1.53-1.04 2.2-.82 2.2-.82.44 1.1.16 1.92.08 2.12.51.56.82 1.27.82 2.15 0 3.07-1.87 3.75-3.65 3.95.29.25.54.73.54 1.48 0 1.07-.01 1.93-.01 2.2 0 .21.15.46.55.38A8.013 8.013 0 0016 8c0-4.42-3.58-8-8-8z\"/></svg>"
#define GH_BTN "<a class=gh href=\"https://github.com/ajdamiao\" target=_blank rel=noopener aria-label=\"GitHub de @ajdamiao\">" GH_SVG "<span>@ajdamiao</span></a>"
#define FOOTER_HTML "<footer><span>Sinkling &middot; DNS that blocks ads and trackers</span><span>created by <a href=\"https://github.com/ajdamiao\" target=_blank rel=noopener>@ajdamiao</a></span></footer>"
#define LANG_SELECT "<select class=lang id=lng aria-label=\"Language\" onchange=\"setLang(this.value,1)\"><option value=en>English</option><option value=pt>Português</option><option value=zh>中文</option></select>"

// ---------------- Traducoes (ingles e a base; pt e zh por cima) ----------------
static const char I18N_JS[] PROGMEM = R"JS(
const D={
'Sinkling · Dashboard':['Sinkling · Painel','Sinkling · 控制台'],
'Sinkling · Setup':['Sinkling · Configurar','Sinkling · 设置'],
'Language':['Idioma','语言'],
'DNS that blocks ads and trackers':['DNS que bloqueia anúncios e rastreadores','拦截广告和跟踪器的 DNS'],
'Sinkling · DNS that blocks ads and trackers':['Sinkling · DNS que bloqueia anúncios e rastreadores','Sinkling · 拦截广告和跟踪器的 DNS'],
'created by':['criado por','作者'],
'setup · step 1 of 2':['configuração · passo 1 de 2','设置 · 第 1 步，共 2 步'],
'Choose your Wi-Fi network':['Escolha sua rede Wi-Fi','选择你的 Wi-Fi 网络'],
'The M5 will join it and become your home\'s ad-blocking DNS.':['O M5 vai entrar nela e virar o DNS que bloqueia anúncios da casa.','M5 会连接到该网络，成为全家拦截广告的 DNS。'],
'Searching for networks…':['Procurando redes…','正在搜索网络…'],
'Search again':['Procurar de novo','重新搜索'],
'No networks found':['Nenhuma rede encontrada','未找到网络'],
' · open':[' · aberta',' · 开放'],
'Network name (SSID)':['Nome da rede (SSID)','网络名称 (SSID)'],
'Password':['Senha','密码'],
'show password':['mostrar senha','显示密码'],
'Static IP (optional, recommended)':['IP fixo (opcional, recomendado)','固定 IP（可选，推荐）'],
'Use an IP outside your router\'s DHCP range. Leave empty for automatic.':['Use um IP fora da faixa do DHCP do roteador. Deixe em branco para automático.','请使用路由器 DHCP 范围之外的 IP。留空则自动获取。'],
'M5 IP':['IP do M5','M5 的 IP'],
'Gateway (router)':['Gateway (roteador)','网关（路由器）'],
'Subnet mask':['Máscara','子网掩码'],
'e.g. 192.168.0.5':['ex.: 192.168.0.5','例如 192.168.0.5'],
'e.g. 192.168.0.1':['ex.: 192.168.0.1','例如 192.168.0.1'],
'Save and connect':['Salvar e conectar','保存并连接'],
'Step 2 of 2':['Passo 2 de 2','第 2 步，共 2 步'],
'Once connected, the M5 screen shows its IP. Set that IP as the':['Depois de conectado, a tela do M5 mostra o IP dele. Coloque esse IP como','连接后，M5 屏幕会显示它的 IP。请在路由器中把该 IP 设为'],
'on your router.':['no roteador.','。'],
'Saved!':['Salvo!','已保存！'],
'The M5 is restarting and will join':['O M5 está reiniciando e vai entrar na rede','M5 正在重启，将连接到'],
'Look at its screen: the IP will show up. Set that IP as the DNS on your router. If the password is wrong, the "Sinkling" network comes back.':['Olhe a tela dele: vai aparecer o IP. Coloque esse IP como DNS no roteador. Se a senha estiver errada, a rede "Sinkling" volta a aparecer.','看它的屏幕：会显示 IP。请在路由器中把该 IP 设为 DNS。如果密码错误，“Sinkling” 网络会重新出现。'],
'Sections':['Seções','栏目'],
'Dashboard':['Painel','面板'],'Log':['Registro','日志'],'Lists':['Listas','列表'],'Allowlist':['Liberados','白名单'],'Settings':['Ajustes','设置'],
'Queries (24h)':['Consultas (24h)','查询（24 小时）'],'Blocked (24h)':['Bloqueadas (24h)','已拦截（24 小时）'],
'Block rate':['Taxa de bloqueio','拦截率'],'of queries in the last 24h':['das consultas nas últimas 24h','占最近 24 小时查询'],
'Domains on the list':['Domínios na lista','列表中的域名'],'Updating lists on the M5':['Atualizando listas no M5','M5 正在更新列表'],
'Last 24 hours':['Últimas 24 horas','最近 24 小时'],'Queries':['Consultas','查询'],'Blocked':['Bloqueadas','已拦截'],
'Queries and blocks per hour':['Consultas e bloqueios por hora','每小时查询与拦截'],
'Top blocked':['Mais bloqueados','拦截排行'],'Recent queries':['Consultas recentes','最近查询'],'See full log →':['Ver registro completo →','查看完整日志 →'],
'Domain':['Domínio','域名'],'Type':['Tipo','类型'],'Device':['Aparelho','设备'],'Client':['Cliente','客户端'],'Status':['Status','状态'],'Ago':['Há','时间'],
'Mascot':['Mascote','吉祥物'],'Customize':['Personalizar','自定义'],'Blocklists':['Listas de bloqueio','拦截列表'],'Manage lists':['Gerenciar listas','管理列表'],
'Project':['Projeto','项目'],'Sinkling is open source, created by':['Sinkling é open source, criado por','Sinkling 是开源项目，作者'],
'Query log':['Registro de consultas','查询日志'],'blocked only':['só bloqueadas','仅显示已拦截'],
'Recommended: with the M5 on USB, run':['Jeito recomendado: com o M5 no USB, rode','推荐：用 USB 连接 M5，在电脑上运行'],
'on your computer. It builds everything in about a minute and fits more domains. The button below downloads straight to the M5 (slower, fits fewer).':['no computador. Monta tudo em ~1 min e cabe mais domínios. O botão abaixo baixa direto no M5 (mais lento, cabe menos).','。约 1 分钟即可完成，并能容纳更多域名。下方按钮会直接在 M5 上下载（更慢，容量更少）。'],
'Blocklist URLs':['URLs das listas','列表网址'],'Save':['Salvar','保存'],'Save and download on the M5':['Salvar e baixar no M5','保存并在 M5 上下载'],
'List':['Lista','列表'],'Domains':['Domínios','域名数'],
'Allowed domains':['Domínios liberados','放行的域名'],'One per line. Also allows every subdomain.':['Um por linha. Libera também todos os subdomínios.','每行一个。其所有子域名也会放行。'],
'Name':['Nome','名字'],'Mascot name':['Nome do mascote','吉祥物名字'],'Random name':['Sortear nome','随机名字'],'Style':['Estilo','造型'],
'Dashboard and M5 screen':['Painel e tela do M5','控制台和 M5 屏幕'],
'The M5 screen has no Chinese font, so it shows English when 中文 is selected.':['A tela do M5 não tem fonte chinesa; com 中文 ela mostra inglês.','M5 屏幕没有中文字体，选择中文时屏幕显示英文。'],
'Upstream DNS':['DNS upstream','上游 DNS'],'Primary':['Primário','首选'],'Secondary':['Secundário','备用'],'Save DNS':['Salvar DNS','保存 DNS'],
'Restart':['Reiniciar','重启'],'Reset stats':['Zerar estatísticas','清零统计'],'Forget Wi-Fi':['Esquecer Wi-Fi','清除 Wi-Fi'],
'Blocking on':['Bloqueio ativo','拦截已开启'],'Paused':['Pausado','已暂停'],'Pause blocking':['Pausar bloqueio','暂停拦截'],'Resume blocking':['Retomar bloqueio','恢复拦截'],
'total':['total','总计'],'lists':['listas','个列表'],'now':['agora','现在'],'nothing blocked yet':['nenhum bloqueio ainda','暂无拦截'],'no queries yet':['sem consultas ainda','暂无查询'],
'Battery':['Bateria','电量'],'charging':['carregando','充电中'],'Free memory':['Memória livre','可用内存'],'Uptime':['Ligado há','运行时间'],
'Lv':['Nv','等级'],'updated':['atualizadas em','更新于'],'never updated':['nunca atualizadas','从未更新'],'list':['lista','列表'],'read':['lidos','已读取'],
'Click to name it':['Clique para dar um nome','点击命名'],'name it':['dar nome','命名'],'Allowed':['Liberado','已放行'],
'Name for device':['Nome para o aparelho','设备名称'],'(leave empty for automatic):':['(deixe vazio para automático):','（留空则自动识别）：'],
'Restarting…':['Reiniciando…','正在重启…'],'Reset counters?':['Zerar contadores?','清零计数？'],
'Forget the Wi-Fi and go back to setup mode?':['Esquecer o Wi-Fi e voltar ao modo configuração?','清除 Wi-Fi 并返回设置模式？'],
'Invalid DNS':['DNS inválido','DNS 无效'],
'Download to the M5 now? It takes a few minutes and replaces the current list.':['Baixar no M5 agora? Leva alguns minutos e substitui a lista atual.','现在在 M5 上下载？需要几分钟，并会替换当前列表。'],
'no space':['sem espaço','空间不足'],'error':['erro','错误'],
'Lists written from the computer. Status shows here when the M5 downloads by itself.':['Listas gravadas pelo computador. O status aparece aqui quando o M5 baixa sozinho.','列表由电脑写入。M5 自行下载时会在此显示状态。'],
'possible names':['nomes possíveis','种可能的名字'],
'Reset mascot':['Apagar mascote','重置吉祥物'],
'Erases name, style and level and starts over from zero. Network stats are kept.':['Apaga nome, estilo e nível e começa do zero. As estatísticas da rede continuam.','清除名字、造型和等级，从零开始。网络统计会保留。'],
'Erase your mascot? Its name, style and level start over from zero, and a new egg hatches. This cannot be undone.':['Apagar seu mascote? Nome, estilo e nível voltam do zero e um ovo novo choca. Não dá para desfazer.','清除你的吉祥物？名字、造型和等级将从零开始，并孵化一颗新蛋。此操作无法撤销。'],
'Hatch again':['Chocar de novo','重新孵化'],
'Restarts the M5 and plays the birth animation with a new random name.':['Reinicia o M5 e mostra a animação de nascimento com um novo nome sorteado.','重启 M5，并以新的随机名字播放孵化动画。'],
'Hatch a new mascot? The M5 restarts and the egg hatches again.':['Chocar um novo mascote? O M5 reinicia e o ovo choca de novo.','孵化一个新的吉祥物？M5 会重启，蛋会重新孵化。'],
};
const LV={en:['Hatchling','Muncher','Hunter','Guardian','Legend','Black hole'],pt:['Filhote','Comilão','Caçador','Guardião','Lenda','Buraco negro'],zh:['幼崽','吃货','猎手','守护者','传奇','黑洞']};
const MN={en:['Shield','Blob','Robot','Cat','Bear','Bunny','Frog','Octopus','Alien','Cloud','Drop','Retro TV'],pt:['Escudo','Bolha','Robô','Gato','Urso','Coelho','Sapo','Polvo','Alien','Nuvem','Gota','TV retrô'],zh:['盾牌','泡泡','机器人','猫咪','小熊','兔子','青蛙','章鱼','外星人','云朵','水滴','复古电视']};
const LOC={en:'en-US',pt:'pt-BR',zh:'zh-CN'};
let L=localStorage.getItem('lang')||'en';
const t=s=>{const r=D[s];return r?(L=='pt'?r[0]:L=='zh'?r[1]:s):s};
const N=n=>Number(n).toLocaleString(LOC[L]);
const F=(n,d)=>Number(n).toLocaleString(LOC[L],{minimumFractionDigits:d,maximumFractionDigits:d});
function applyI18n(){
document.documentElement.lang=L=='pt'?'pt-BR':L=='zh'?'zh-CN':'en';
const w=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);let n;
while(n=w.nextNode()){const p=n.parentNode.nodeName;if(p=='SCRIPT'||p=='STYLE'||p=='TEXTAREA')continue;
if(n.__en===undefined)n.__en=n.nodeValue;const k=n.__en.trim();if(k&&D[k])n.nodeValue=n.__en.replace(k,t(k))}
document.querySelectorAll('[placeholder],[aria-label],[title]').forEach(e=>{['placeholder','aria-label','title'].forEach(a=>{
if(!e.hasAttribute(a))return;const o='en'+a.replace('-','');if(e.dataset[o]===undefined)e.dataset[o]=e.getAttribute(a);e.setAttribute(a,t(e.dataset[o]))})});
if(document.__title===undefined)document.__title=document.title;document.title=t(document.__title);
const s=document.getElementById('lng');if(s)s.value=L}
function setLang(l,save){L=l;localStorage.setItem('lang',l);applyI18n();if(save)fetch('/api/lang',{method:'POST',body:new URLSearchParams({l})});if(window.onLang)onLang()}
applyI18n();
fetch('/api/lang').then(r=>r.text()).then(l=>{l=l.trim();if(l&&l!=L)setLang(l,0)}).catch(()=>{});
)JS";

// ---------------- Portal de configuracao ----------------
static const char PORTAL_HTML[] PROGMEM = R"HTML(<!doctype html><html lang=en><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>Sinkling · Setup</title>
<link rel=stylesheet href=/style.css>)HTML" FAVICON R"HTML(</head><body><div class=wrap style="max-width:560px">
<header><div class=brand><div class=logo>)HTML" LOGO_SVG R"HTML(</div><div><h1>Sinkling</h1><span class="muted mono" style="font-size:12px">setup · step 1 of 2</span></div></div>)HTML" LANG_SELECT R"HTML(</header>
<section class=card><h2>Choose your Wi-Fi network</h2>
<p class=muted style="margin:0">The M5 will join it and become your home's ad-blocking DNS.</p>
<div id=l class=muted style="display:flex;flex-direction:column;gap:6px">Searching for networks…</div>
<button type=button onclick=scan(1)>Search again</button></section>
<form class=card method=post action=/save>
<div><label for=s>Network name (SSID)</label><input name=s id=s required autocomplete=off></div>
<div><label for=p>Password</label><input name=p id=p type=password></div>
<label style="display:flex;align-items:center;gap:8px"><input type=checkbox style="width:auto" onclick="p.type=this.checked?'text':'password'"> show password</label>
<details><summary class=muted style="cursor:pointer">Static IP (optional, recommended)</summary>
<p class=muted style="font-size:13px">Use an IP outside your router's DHCP range. Leave empty for automatic.</p>
<label for=ip>M5 IP</label><input name=ip id=ip placeholder="e.g. 192.168.0.5">
<label for=gw>Gateway (router)</label><input name=gw id=gw placeholder="e.g. 192.168.0.1">
<label for=mk>Subnet mask</label><input name=mk id=mk placeholder="255.255.255.0"></details>
<button class=pri>Save and connect</button></form>
<section class=card><h2>Step 2 of 2</h2><p class=muted style="margin:0">Once connected, the M5 screen shows its IP. Set that IP as the <b style="color:#ECEDEF">DNS</b> on your router.</p></section>
)HTML" FOOTER_HTML R"HTML(</div>
<script src=/i18n.js></script>
<script>
function esc(t){return t.replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))}
function scan(f){l.textContent=t('Searching for networks…');fetch('/scan'+(f?'?f=1':'')).then(r=>r.json()).then(a=>{
if(!a.length){l.textContent=t('No networks found');return}
l.innerHTML=a.map(n=>`<button type=button class=net data-s="${esc(n[0])}" onclick="s.value=this.dataset.s;p.focus()"><span>${esc(n[0])}${n[2]?'':t(' · open')}</span><span class="muted mono">${n[1]} dBm</span></button>`).join('')})}
scan(0)</script></body></html>)HTML";

static const char SAVED_HTML[] PROGMEM = R"HTML(<!doctype html><html lang=en><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>Sinkling</title><link rel=stylesheet href=/style.css>)HTML" FAVICON R"HTML(</head>
<body><div class=wrap style="max-width:560px"><header><div class=brand><div class=logo>)HTML" LOGO_SVG R"HTML(</div><h1>Sinkling</h1></div></header>
<section class=card><h2 class=ac>Saved!</h2>
<p style="margin:0"><span>The M5 is restarting and will join</span> <b>%SSID%</b>.</p>
<p class=muted style="margin:0">Look at its screen: the IP will show up. Set that IP as the DNS on your router. If the password is wrong, the "Sinkling" network comes back.</p></section>
)HTML" FOOTER_HTML R"HTML(</div><script src=/i18n.js></script></body></html>)HTML";

// ---------------- Painel (modo normal) ----------------
static const char DASH_HTML[] PROGMEM = R"HTML(<!doctype html><html lang=en><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>Sinkling · Dashboard</title>
)HTML" FONTS_LINK R"HTML(<link rel=stylesheet href=/style.css>)HTML" FAVICON R"HTML(</head><body><div class=wrap>
<header><div class=brand><div class=logo>)HTML" LOGO_SVG R"HTML(</div><div><h1>Sinkling</h1><span class="muted mono" style="font-size:12px" id=addr>…</span></div></div>
<div style="display:flex;align-items:center;gap:12px;flex-wrap:wrap">)HTML" GH_BTN R"HTML(<span class=pill id=pill><i></i><span id=pt>…</span></span><button class=pri id=tg onclick=tog()>…</button></div></header>
<nav aria-label="Sections"><button data-t=dash class=on>Dashboard</button><button data-t=log>Log</button><button data-t=lists>Lists</button><button data-t=allow>Allowlist</button><button data-t=cfg>Settings</button></nav>

<div id=dash class=tab style="display:flex;flex-direction:column;gap:12px">
<section class=grid>
<div class="card stat"><span class=l>Queries (24h)</span><span class=v id=q24>–</span><span class=s id=qt></span></div>
<div class="card stat"><span class=l>Blocked (24h)</span><span class="v ac" id=b24>–</span><span class=s id=bt></span></div>
<div class="card stat"><span class=l>Block rate</span><span class=v id=pc>–</span><span class=s>of queries in the last 24h</span></div>
<div class="card stat"><span class=l>Domains on the list</span><span class=v id=dm>–</span><span class=s id=lc></span></div></section>
<div class=card id=updc style="display:none"><h2>Updating lists on the M5</h2><div class=track><b id=ubar style="width:0"></b></div><span class=muted id=ui></span></div>
<div class=row>
<section class="card grow"><div style="display:flex;flex-wrap:wrap;justify-content:space-between;gap:8px"><h2>Last 24 hours</h2>
<div class=legend><span><i style="background:#2C3038"></i>Queries</span><span><i style="background:#3DDC84"></i>Blocked</span></div></div>
<div class=chart id=chart role=img aria-label="Queries and blocks per hour"></div><div class=axis id=axis></div></section>
<section class="card side"><h2>Top blocked</h2><div id=top style="display:flex;flex-direction:column;gap:14px"></div></section></div>
<div class=row>
<section class="card grow"><div style="display:flex;justify-content:space-between;align-items:center"><h2>Recent queries</h2><a href=# onclick="go('log');return false" class=muted style="font-size:13px">See full log →</a></div>
<div class=tbl><table><thead><tr><th>Domain</th><th>Type</th><th>Device</th><th>Client</th><th style="text-align:right">Status</th></tr></thead><tbody id=rec></tbody></table></div></section>
<section class=side style="display:flex;flex-direction:column;gap:12px;min-width:0">
<div class=card><h2>Mascot</h2>
<div style="display:flex;align-items:center;gap:14px"><canvas class=px id=pcv width=80 height=64 style="width:80px;height:64px;flex-shrink:0"></canvas>
<div style="display:flex;flex-direction:column;gap:6px;min-width:0;flex:1"><span id=pn style="font-size:20px;font-weight:600;letter-spacing:-.01em;overflow-wrap:anywhere">–</span><span class="muted mono" id=plv style="font-size:12px"></span>
<div style="height:6px;background:var(--ln);border-radius:3px"><div id=pbar style="height:6px;width:0;background:var(--ac);border-radius:3px"></div></div></div></div>
<button onclick="go('cfg')">Customize</button></div>
<div class=card><h2>Device</h2><div id=dev style="display:flex;flex-direction:column;gap:12px"></div>
<div style="display:flex;flex-direction:column;gap:6px"><div class="kv muted" style="font-size:12px"><span>Flash</span><span id=fl></span></div><div class=track style="height:6px"><b id=flb style="height:6px;background:#ECEDEF"></b></div></div></div>
<div class=card><h2>Blocklists</h2><p class=muted style="margin:0" id=lsum></p><button onclick="go('lists')">Manage lists</button></div>
<div class=card><h2>Project</h2><p style="margin:0"><span>Sinkling is open source, created by</span> <a class=ac href="https://github.com/ajdamiao" target=_blank rel=noopener>@ajdamiao</a>.</p>
<p class="muted mono" style="margin:0;font-size:12px">github.com/ajdamiao</p>)HTML" GH_BTN R"HTML(</div></section></div></div>

<div id=log class=tab style="display:none"><section class=card><div style="display:flex;justify-content:space-between;flex-wrap:wrap;gap:8px"><h2>Query log</h2>
<label style="display:flex;align-items:center;gap:8px;margin:0"><input type=checkbox id=ob style="width:auto"> blocked only</label></div>
<div class=tbl><table><thead><tr><th>Domain</th><th>Type</th><th>Device</th><th>Client</th><th>Status</th><th style="text-align:right">Ago</th></tr></thead><tbody id=lg></tbody></table></div></section></div>

<div id=lists class=tab style="display:none;flex-direction:column;gap:12px"><section class=card><h2>Blocklists</h2>
<p class=muted style="margin:0"><span>Recommended: with the M5 on USB, run</span> <span class=mono>./atualizar_listas.sh</span> <span>on your computer. It builds everything in about a minute and fits more domains. The button below downloads straight to the M5 (slower, fits fewer).</span></p>
<textarea id=lt aria-label="Blocklist URLs"></textarea>
<div style="display:flex;gap:8px;flex-wrap:wrap"><button class=pri onclick=saveL(0)>Save</button><button onclick=saveL(1)>Save and download on the M5</button></div></section>
<section class=card><div class=tbl><table><thead><tr><th>List</th><th>Status</th><th style="text-align:right">Domains</th></tr></thead><tbody id=ls></tbody></table></div></section></div>

<div id=allow class=tab style="display:none"><section class=card><h2>Allowed domains</h2><p class=muted style="margin:0">One per line. Also allows every subdomain.</p>
<textarea id=at aria-label="Allowed domains"></textarea><div><button class=pri onclick=saveA()>Save</button></div></section></div>

<div id=cfg class=tab style="display:none;flex-direction:column;gap:12px">
<section class=card><h2>Mascot</h2>
<form onsubmit="return pren(event)" style="display:flex;flex-direction:column;gap:8px"><label for=pin style="margin:0">Name</label>
<div style="display:flex;gap:8px;flex-wrap:wrap"><input id=pin maxlength=18 placeholder="Mascot name" style="flex:1 1 200px;min-width:0"><button type=submit class=pri>Save</button><button type=button onclick="prnd()">Random name</button></div></form>
<p class=muted id=pcomb style="margin:0;font-size:12px"></p>
<label style="margin:0">Style</label><div class=mdls id=mdls></div>
<div style="display:flex;gap:12px;align-items:center;flex-wrap:wrap;padding-top:4px;border-top:1px solid var(--ln)"><button type=button class=warn onclick="hatch()">Hatch again</button><span class=muted style="font-size:13px">Restarts the M5 and plays the birth animation with a new random name.</span></div>
<div style="display:flex;gap:12px;align-items:center;flex-wrap:wrap"><button type=button class=warn onclick="wipe()">Reset mascot</button><span class=muted style="font-size:13px">Erases name, style and level and starts over from zero. Network stats are kept.</span></div></section>
<section class=card><h2>Language</h2><label for=lng style="margin:0">Dashboard and M5 screen</label>)HTML" LANG_SELECT R"HTML(
<p class=muted style="margin:0;font-size:13px">The M5 screen has no Chinese font, so it shows English when 中文 is selected.</p></section>
<section class=card><h2>Upstream DNS</h2>
<div class=grid><div><label for=d1>Primary</label><input id=d1 class=mono></div><div><label for=d2>Secondary</label><input id=d2 class=mono></div></div>
<p class=muted style="margin:0;font-size:13px">1.1.1.1 Cloudflare · 8.8.8.8 Google · 9.9.9.9 Quad9 · 94.140.14.14 AdGuard</p><div><button class=pri onclick=saveD()>Save DNS</button></div></section>
<section class=card><h2>Device</h2><div style="display:flex;gap:8px;flex-wrap:wrap">
<button onclick="post('/api/reboot').then(()=>alert(t('Restarting…')))">Restart</button>
<button class=warn onclick="confirm(t('Reset counters?'))&&post('/api/clearstats')">Reset stats</button>
<button class=warn onclick="confirm(t('Forget the Wi-Fi and go back to setup mode?'))&&post('/api/reset')">Forget Wi-Fi</button></div></section></div>
)HTML" FOOTER_HTML R"HTML(</div>
<script src=/i18n.js></script>
<script>
const $=i=>document.getElementById(i),AC='#3DDC84',AM='#F5A524';
const T={1:'A',28:'AAAA',5:'CNAME',12:'PTR',15:'MX',16:'TXT',33:'SRV',65:'HTTPS',64:'SVCB',6:'SOA',2:'NS'};
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const ago=s=>s<60?s+'s':s<3600?Math.floor(s/60)+'min':s<86400?Math.floor(s/3600)+'h':Math.floor(s/86400)+'d';
const post=(u,b)=>fetch(u,{method:'POST',body:b?new URLSearchParams(b):null});
// mascote: os mesmos 12 corpos do firmware
const B=[['..##........##..','.####......####.','.##############.','################','################','################','################','################','.##############.','.##############.','..############..','...##########...','.....######.....','.......##.......'],
['......####......','....########....','...##########...','..############..','.##############.','.##############.','################','################','################','################','################','.##############.','.##.###..###.##.','................'],
['.......**.......','.......##.......','..############..','.##############.','.##############.','################','################','################','################','.##############.','.##############.','..############..','...##......##...','..###......###..'],
['.#............#.','.##..........##.','.###........###.','.##############.','################','################','################','################','################','.##############.','..############..','..############..','..##..####..##..','..##........##..'],
['.###........###.','##+##......##+##','################','################','################','################','################','################','################','.##############.','.##############.','..############..','...##########...','....###..###....'],
['..##........##..','..#+#......#+#..','..#+#......#+#..','.##############.','################','################','################','################','################','.##############.','..############..','...##########...','...###....###...','................'],
['..####....####..','.######..######.','################','################','################','################','################','################','################','################','.##############.','..############..','.####......####.','................'],
['.....######.....','...##########...','..############..','.##############.','.##############.','.##############.','################','################','################','.##############.','.##.###..###.##.','.#..#.#..#.#..#.','#..#..#..#..#..#','................'],
['..*..........*..','...#........#...','..############..','.##############.','################','################','################','################','.##############.','..############..','...##########...','....########....','.....######.....','......####......'],
['....###.........','...#####..###...','..######.#####..','.##############.','################','################','################','################','################','################','.##############.','..############..','................','................'],
['.......##.......','......####......','.....######.....','....########....','...##########...','..############..','.##############.','################','################','################','.##############.','.##############.','..############..','....########....'],
['...*........*...','....#......#....','.....#....#.....','################','#++++++++++++++#','#++++++++++++++#','#++++++++++++++#','#++++++++++++++#','#++++++++++++++#','#++++++++++++++#','#++++++++++++++#','################','.##..........##.','.##..........##.']];
function pet(c,m){const x=c.getContext('2d'),p=c.width/20,C={'#':AC,'+':'#227a4a','*':AM};x.clearRect(0,0,c.width,c.height);
const r=(a,b,w,h,f)=>{x.fillStyle=f;x.fillRect((a+2)*p,(b+1)*p,w*p,h*p)};
B[m].forEach((row,y)=>[...row].forEach((ch,i)=>{if(C[ch])r(i,y,1,1,C[ch])}));
r(4,4,2,2,'#050607');r(10,4,2,2,'#050607');r(5,4,1,1,'#ECEDEF');r(11,4,1,1,'#ECEDEF');[[6,8],[9,8],[7,9],[8,9]].forEach(q=>r(q[0],q[1],1,1,'#050607'))}
let J=null,PM=-1;
function mdls(){$('mdls').innerHTML=B.map((_,i)=>`<button type=button class="mdl${i==PM?' on':''}" onclick="pmod(${i})" aria-pressed=${i==PM}><canvas class=px width=60 height=48 style="width:60px;height:48px"></canvas>${esc(MN[L][i])}</button>`).join('');
document.querySelectorAll('#mdls canvas').forEach((c,i)=>pet(c,i))}
function go(n){document.querySelectorAll('nav button').forEach(x=>x.classList.toggle('on',x.dataset.t==n));
document.querySelectorAll('.tab').forEach(x=>x.style.display=x.id==n?'flex':'none');
if(n=='lists')loadL();if(n=='allow')loadA();if(n=='cfg'){loadD();mdls()}}
document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>go(b.dataset.t));
function row(e,age){return `<tr><td class=d>${esc(e[0])}</td><td class=muted>${T[e[3]]||e[3]}</td><td><button class="nm${e[5]?'':' no'}" onclick="ren('${e[2]}','${esc(e[5]).replace(/'/g,'')}')" title="${t('Click to name it')}">${e[5]?esc(e[5]):t('name it')}</button></td><td class="muted d">${e[2]}</td><td style="${age?'':'text-align:right;'}color:${e[1]?AC:'#8B9099'};font-weight:500">${e[1]?t('Blocked'):t('Allowed')}</td>${age?`<td class=muted style="text-align:right">${ago(e[4])}</td>`:''}</tr>`}
function draw(){const j=J;if(!j)return;
$('addr').textContent=j.ip+' · sinkling.local';
$('pill').style.color=j.en?AC:AM;$('pt').textContent=t(j.en?'Blocking on':'Paused');$('tg').textContent=t(j.en?'Pause blocking':'Resume blocking');
let q=0,b=0,mx=1;j.h.forEach(h=>{q+=h[0];b+=h[1];mx=Math.max(mx,h[0])});
$('q24').textContent=N(q);$('qt').textContent=t('total')+': '+N(j.q);$('b24').textContent=N(b);$('b24').style.color=j.en?AC:'#8B9099';$('bt').textContent=t('total')+': '+N(j.b);
$('pc').textContent=F(q?100*b/q:0,1)+'%';$('dm').textContent=N(j.dom);$('lc').textContent=j.lc+' '+t('lists');
$('chart').innerHTML=j.h.map(h=>`<div style="height:${Math.max(2,Math.round(h[0]/mx*180))}px"><b style="height:${h[0]?Math.round(h[1]/h[0]*100):0}%"></b></div>`).join('');
const H=new Date().getHours(),hh=k=>String((H-k+24)%24).padStart(2,'0')+'h';$('axis').innerHTML=[23,18,12,6].map(k=>`<span>${hh(k)}</span>`).join('')+`<span>${t('now')}</span>`;
const tm=j.top.length?j.top[0][1]:1;$('top').innerHTML=j.top.slice(0,6).map(x=>`<div style="display:flex;flex-direction:column;gap:6px"><div class=kv><span style="overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-family:Inter,sans-serif;font-size:13px">${esc(x[0])}</span><span class=muted>${N(x[1])}</span></div><div class=track><b style="width:${Math.round(x[1]/tm*100)}%"></b></div></div>`).join('')||`<span class=muted>${t('nothing blocked yet')}</span>`;
$('rec').innerHTML=j.log.slice(0,7).map(e=>row(e,0)).join('')||`<tr><td class=muted>${t('no queries yet')}</td></tr>`;
$('lg').innerHTML=j.log.filter(e=>!$('ob').checked||e[1]).map(e=>row(e,1)).join('');
const dv=[['IP',j.ip],['Upstream',j.us],['Wi-Fi',j.rssi+' dBm'],[t('Battery'),j.bat+'%'+(j.chg?' · '+t('charging'):'')],[t('Free memory'),N(Math.round(j.heap/1024))+' KB'],[t('Uptime'),ago(j.up)]];
$('dev').innerHTML=dv.map(k=>`<div class=kv><span class=muted>${k[0]}</span><span>${esc(k[1])}</span></div>`).join('');
$('fl').textContent=F(j.fu/1048576,2)+' / '+F(j.ft/1048576,2)+' MB';$('flb').style.width=Math.round(100*j.fu/j.ft)+'%';
if(j.pn!==undefined){$('pn').textContent=j.pn;$('plv').textContent=t('Lv')+' '+j.plv+' · '+LV[L][j.plv-1]+' · '+MN[L][j.pmod];$('pbar').style.width=Math.round(j.pf*100)+'%';$('pcomb').textContent=N(j.pc)+' '+t('possible names');
if(j.pmod!=PM){PM=j.pmod;pet($('pcv'),PM);if($('cfg').style.display!='none')mdls()}}
$('lsum').textContent=j.lc+' '+t('lists')+' · '+(j.lu>1?t('updated')+' '+new Date(j.lu*1000).toLocaleString(LOC[L],{day:'2-digit',month:'2-digit',hour:'2-digit',minute:'2-digit'}):t('never updated'));
$('updc').style.display=j.upd?'flex':'none';if(j.upd){$('ubar').style.width=(100*j.ul/Math.max(1,j.nl))+'%';$('ui').textContent=`${t('list')} ${j.ul}/${j.nl} · ${j.un} · ${N(j.ua)} ${t('read')}`}}
async function st(){try{J=await(await fetch('/api/stats')).json();if(J.lang&&J.lang!=L)setLang(J.lang,0);draw()}catch(e){}}
window.onLang=()=>{draw();if($('cfg').style.display!='none')mdls()};
setInterval(st,2000);st();if(location.hash.length>1)go(location.hash.slice(1));
function tog(){post('/api/toggle').then(st)}
function pclean(v){return v.normalize('NFD').replace(/[̀-ͯ]/g,'').replace(/[^\x20-\x7e]/g,'').trim().slice(0,18)}
function pren(e){e.preventDefault();const n=pclean($('pin').value);if(!n)return false;post('/api/pet',{n}).then(()=>{$('pin').value='';st()});return false}
function prnd(){post('/api/pet',{rnd:1}).then(st)}
function hatch(){if(confirm(t('Hatch a new mascot? The M5 restarts and the egg hatches again.'))){post('/api/pet',{reset:1});alert(t('Restarting…'))}}
function wipe(){if(confirm(t('Erase your mascot? Its name, style and level start over from zero, and a new egg hatches. This cannot be undone.'))){post('/api/pet',{reset:'all'});alert(t('Restarting…'))}}
function pmod(i){PM=i;mdls();pet($('pcv'),i);post('/api/pet',{m:i}).then(st)}
function ren(ip,cur){const n=prompt(t('Name for device')+' '+ip+' '+t('(leave empty for automatic):'),cur);if(n!==null)post('/api/name',{ip,n}).then(st)}
async function loadL(){const j=await(await fetch('/api/lists')).json();$('lt').value=j.text;
$('ls').innerHTML=j.st.map(s=>`<tr><td class=d>${esc(s[0])}</td><td style="color:${s[1]==200?AC:AM}">${s[1]==200?'OK':s[1]==-2?t('no space'):t('error')+' '+s[1]}</td><td class=muted style="text-align:right">${N(s[2])}</td></tr>`).join('')||`<tr><td class=muted>${t('Lists written from the computer. Status shows here when the M5 downloads by itself.')}</td></tr>`}
function saveL(u){post('/api/lists',{t:$('lt').value}).then(()=>{if(u&&confirm(t('Download to the M5 now? It takes a few minutes and replaces the current list.')))post('/api/update');else alert(t('Saved!'))})}
async function loadA(){$('at').value=await(await fetch('/api/allow')).text()}
function saveA(){post('/api/allow',{t:$('at').value}).then(()=>alert(t('Saved!')))}
async function loadD(){const j=await(await fetch('/api/dns')).json();$('d1').value=j.d1;$('d2').value=j.d2}
function saveD(){post('/api/dns',{d1:$('d1').value,d2:$('d2').value}).then(r=>alert(r.ok?t('Saved!'):t('Invalid DNS')))}
</script></body></html>)HTML";
