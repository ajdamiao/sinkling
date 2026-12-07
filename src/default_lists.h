#pragma once

// Listas padrao (mesmo estilo do Pi-hole / firebog "ticked lists" + HaGeZi).
// Ordem = prioridade: se o flash encher, as ultimas ficam de fora.
// Aceita formatos: hosts (0.0.0.0 dominio), dominio puro e adblock (||dominio^).
static const char DEFAULT_LISTS[] = R"LISTS(# === Anuncios (principais) ===
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/pro-onlydomains.txt
https://raw.githubusercontent.com/StevenBlack/hosts/master/hosts
https://adaway.org/hosts.txt
https://v.firebog.net/hosts/Admiral.txt
https://raw.githubusercontent.com/anudeepND/blacklist/master/adservers.txt
https://v.firebog.net/hosts/Easylist.txt
https://pgl.yoyo.org/adservers/serverlist.php?hostformat=hosts&showintro=0&mimetype=plaintext
https://raw.githubusercontent.com/FadeMind/hosts.extras/master/UncheckyAds/hosts
https://raw.githubusercontent.com/bigdargon/hostsVN/master/hosts
# === Rastreamento / telemetria ===
https://v.firebog.net/hosts/Easyprivacy.txt
https://v.firebog.net/hosts/Prigent-Ads.txt
https://raw.githubusercontent.com/FadeMind/hosts.extras/master/add.2o7Net/hosts
https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/hosts/spy.txt
https://hostfiles.frogeye.fr/firstparty-trackers-hosts.txt
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/native.samsung-onlydomains.txt
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/native.xiaomi-onlydomains.txt
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/native.tiktok-onlydomains.txt
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/native.lgwebos-onlydomains.txt
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/native.amazon-onlydomains.txt
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/native.winoffice-onlydomains.txt
# === Suspeitos ===
https://raw.githubusercontent.com/PolishFiltersTeam/KADhosts/master/KADhosts.txt
https://raw.githubusercontent.com/FadeMind/hosts.extras/master/add.Spam/hosts
https://v.firebog.net/hosts/static/w3kbl.txt
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/fake-onlydomains.txt
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/popupads-onlydomains.txt
# === Malware / phishing / golpes ===
https://raw.githubusercontent.com/DandelionSprout/adfilt/master/Alternate%20versions%20Anti-Malware%20List/AntiMalwareHosts.txt
https://v.firebog.net/hosts/Prigent-Crypto.txt
https://raw.githubusercontent.com/FadeMind/hosts.extras/master/add.Risk/hosts
https://raw.githubusercontent.com/Spam404/lists/master/main-blacklist.txt
https://raw.githubusercontent.com/AssoEchap/stalkerware-indicators/master/generated/hosts
# === Listas grandes (completam o espaco que sobrar no flash) ===
https://v.firebog.net/hosts/AdguardDNS.txt
https://raw.githubusercontent.com/hagezi/dns-blocklists/main/wildcard/tif.mini-onlydomains.txt
https://phishing.army/download/phishing_army_blocklist_extended.txt
)LISTS";

// Liberados por padrao (evitam quebrar apps comuns). Libera tambem subdominios.
static const char DEFAULT_ALLOW[] = R"ALLOW(# Um dominio por linha. Libera tambem os subdominios.
clients1.google.com
clients2.google.com
clients3.google.com
clients4.google.com
connectivitycheck.gstatic.com
android.clients.google.com
s.youtube.com
video-stats.l.google.com
www.googleadservices.com
dl.dropboxusercontent.com
ocsp.apple.com
captive.apple.com
gsp-ssl.ls.apple.com
msftconnecttest.com
)ALLOW";

// Bloqueio embutido: funciona mesmo antes de baixar as listas.
static const char* const BUILTIN_BLOCK[] = {
  "doubleclick.net", "googlesyndication.com", "googleadservices.com", "google-analytics.com",
  "googletagservices.com", "adservice.google.com", "app-measurement.com", "adnxs.com",
  "adsrvr.org", "advertising.com", "taboola.com", "outbrain.com", "criteo.com", "criteo.net",
  "scorecardresearch.com", "quantserve.com", "moatads.com", "amazon-adsystem.com",
  "pubmatic.com", "rubiconproject.com", "openx.net", "casalemedia.com", "adform.net",
  "smartadserver.com", "adcolony.com", "applovin.com", "unityads.unity3d.com",
  "ads.linkedin.com", "analytics.tiktok.com", "ads.tiktok.com", "mopub.com", "inmobi.com",
  "chartboost.com", "vungle.com", "startappservice.com", "2mdn.net", "zedo.com", "media.net",
  "revcontent.com", "mgid.com", "propellerads.com", "popads.net", "popcash.net", "adsterra.com",
  "exoclick.com", "juicyads.com", "trafficjunky.net", "hotjar.com", "mouseflow.com",
  "crazyegg.com", "flurry.com", "doubleverify.com", "adsafeprotected.com", "yieldmo.com",
  "sharethrough.com", "teads.tv", "33across.com", "bidswitch.net", "contextweb.com",
  "sovrn.com", "lijit.com", "indexww.com", "gumgum.com", "sonobi.com", "spotxchange.com",
  "adroll.com", "ads-twitter.com", "ads.yahoo.com", "adtechus.com", "serving-sys.com",
  "adsymptotic.com", "yieldlab.net", "adition.com", "admob.com",
};
