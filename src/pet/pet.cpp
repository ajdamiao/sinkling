#include "pet/pet.h"
#include <Preferences.h>
#include <algorithm>
#include <WiFi.h>
#include <time.h>
#include "core/state.h"
#include "core/i18n.h"

namespace Pet {

// ---------- names: a single word, no numbers ----------
// Names that work in any language: short, easy to pronounce and with no bad meaning.
// ASCII only (the M5 fonts have no accented characters).
static const char* const FIRST[] PROGMEM = {
  "Mochi", "Tofu", "Miso", "Yuzu", "Boba", "Taco", "Nacho", "Sushi", "Ramen", "Udon", "Bao", "Waffle", "Muffin",
  "Cookie", "Donut", "Bagel", "Pretzel", "Churro", "Pudding", "Biscuit", "Cupcake", "Brownie", "Toffee", "Fudge",
  "Caramel", "Mango", "Kiwi", "Papaya", "Lychee", "Coco", "Peanut", "Pickle", "Noodle", "Nugget", "Popcorn",
  "Wasabi", "Matcha", "Latte", "Mocha", "Cocoa", "Gelato", "Falafel", "Paprika", "Pepper", "Ginger", "Basil",
  "Olive", "Truffle", "Sesame", "Mint", "Panda", "Koala", "Lemur", "Llama", "Alpaca", "Dodo", "Yak", "Gecko",
  "Axolotl", "Capybara", "Tapir", "Quokka", "Wombat", "Puffin", "Hamster", "Bison", "Okapi", "Narwhal", "Manatee",
  "Meerkat", "Toucan", "Kakapo", "Fennec", "Lynx", "Ocelot", "Orca", "Beluga", "Tuna", "Nova", "Luna", "Orbit",
  "Comet", "Astro", "Quasar", "Pulsar", "Nebula", "Vega", "Sirius", "Rigel", "Lyra", "Orion", "Atlas", "Titan", "Io",
  "Cosmo", "Photon", "Proton", "Quark", "Ion", "Neon", "Argon", "Xenon", "Helio", "Zenith", "Pixel", "Byte", "Bit",
  "Glitch", "Kernel", "Cache", "Ping", "Pong", "Proxy", "Socket", "Router", "Modem", "Nibble", "Chip", "Diode",
  "Vector", "Sprite", "Macro", "Blip", "Bloop", "Zip", "Zap", "Boop", "Fizz", "Buzz", "Ziggy", "Momo", "Koko",
  "Kiki", "Lulu", "Mimi", "Nini", "Pipo", "Tutu", "Zuzu", "Bubu", "Kiko", "Nico", "Tico", "Gizmo", "Widget",
  "Doodle", "Sparky", "Bubbles", "Pogo", "Yoyo", "Zigzag", "Bingo", "Bongo", "Tango", "Mambo", "Samba", "Disco",
  "Rumba", "Polka", "Echo", "Pixie", "Fuzzy", "Puff", "Fluff", "Squish", "Wobble", "Jelly", "Bean", "Button",
  "Pebble", "Sprout", "Twig", "Acorn", "Clover", "Maple", "Willow", "Cedar", "Juniper", "Sage", "Fern", "Moss",
  "Ivy", "Lotus", "Poppy", "Tulip", "Daisy", "Iris", "Coral", "Pearl", "Opal", "Jade", "Ruby", "Onyx", "Topaz",
  "Quartz", "Flint", "Cobalt", "Copper", "Zinc", "Ember", "Blaze", "Spark", "Storm", "Breeze", "Misty", "Frost",
  "Snowy", "Sunny", "Thunder", "Bolt", "Zuri", "Kobi", "Tika", "Lumo", "Nim", "Oli", "Rumi", "Yuki", "Hana", "Kai",
  "Leo", "Milo", "Otto", "Hugo", "Felix", "Oscar", "Theo", "Rex", "Bruno", "Remy", "Enzo", "Lola", "Mika", "Nori",
  "Taro", "Kuma", "Suki", "Tomo", "Zola", "Juno", "Pax", "Bix", "Dex", "Jinx", "Lux", "Vox", "Zed", "Kip", "Pip",
  "Moxie", "Zippy", "Peppy", "Bonbon", "Aiko", "Akira", "Ami", "Anzu", "Aria", "Arlo", "Axel", "Banjo", "Barley",
  "Benji", "Blu", "Bobo", "Boomer", "Brio", "Buddy", "Bunbun", "Buster", "Cairo", "Cali", "Calypso", "Chai", "Chewy",
  "Chico", "Cinna", "Cleo", "Clio", "Crumb", "Cuddles", "Dali", "Dash", "Dino", "Domo", "Dot", "Dumpling", "Eko",
  "Elio", "Emi", "Fifi", "Figo", "Fizzy", "Flip", "Gigi", "Goji", "Gumbo", "Gummy", "Happy", "Hiro", "Honey", "Hops",
  "Huggy", "Inka", "Indigo", "Inky", "Jazz", "Jojo", "Joy", "Juju", "Kafka", "Kalo", "Kami", "Kayo", "Kenji",
  "Kimchi", "Kira", "Kito", "Koda", "Koji", "Kona", "Kumo", "Kuro", "Lala", "Lemon", "Limo", "Lolo", "Lotti",
  "Lucky", "Lumi", "Lupo", "Mako", "Mars", "Maru", "Melon", "Meru", "Miko", "Mila", "Mimo", "Miro", "Mito", "Mojo",
  "Moko", "Moon", "Muna", "Nabi", "Neko", "Niko", "Nilo", "Nina", "Nomi", "Nubi", "Nuno", "Oki", "Ollie", "Omi",
  "Orzo", "Ozzy", "Paco", "Pancake", "Pando", "Peaches", "Pesto", "Petal", "Piko", "Pinto", "Pippin", "Plum", "Poko",
  "Polo", "Pompom", "Ponzu", "Popo", "Pudge", "Pumpkin", "Quinoa", "Raku", "Rami", "Reno", "Rico", "Rio", "Riri",
  "Roro", "Rollo", "Rocky", "Roo", "Rosco", "Rufus", "Saki", "Salsa", "Sami", "Scoop", "Shiba", "Skippy", "Sky",
  "Soba", "Sol", "Sora", "Spud", "Sumo", "Suri", "Taki", "Tama", "Tapioca", "Tater", "Teddy", "Teko", "Tempo",
  "Tiki", "Timo", "Tito", "Toto", "Toki", "Trixie", "Tuki", "Turbo", "Ubu", "Ume", "Uni", "Vivi", "Wiki", "Wiggles",
  "Wink", "Yami", "Yoko", "Yumi", "Yuno", "Zen", "Zico", "Zimo", "Zizi", "Zoe", "Zoom", "Zumo", "Apricot", "Avocado",
  "Brie", "Cashew", "Chickpea", "Clementine", "Crouton", "Dango", "Fig", "Gnocchi", "Granola", "Guava", "Hazel",
  "Jasmine", "Lentil", "Lime", "Macaron", "Marzipan", "Nutmeg", "Paella", "Peach", "Pecan", "Pistachio", "Quince",
  "Radish", "Raisin", "Risotto", "Saffron", "Scone", "Sorbet", "Taffy", "Tamale", "Tempura", "Walnut", "Yam",
  "Badger", "Beaver", "Chinchilla", "Corgi", "Dingo", "Ferret", "Gibbon", "Hedgehog", "Ibis", "Iguana", "Marmot",
  "Mongoose", "Moose", "Otter", "Pangolin", "Penguin", "Platypus", "Possum", "Raccoon", "Sloth", "Squid", "Walrus",
  "Wallaby", "Yeti", "Zebra",
};
static const int NF = sizeof(FIRST) / sizeof(FIRST[0]);

static Preferences prefs;
static String      s_name;
static bool        s_born = false;
static uint8_t     s_model = 0;
static uint8_t     s_acc = 0;
static uint32_t    s_base = 0;   // total blocked when the mascot was born from scratch

uint32_t combos() { return (uint32_t)NF; }

String randomName() {
  String n;
  do {  // never repeat the current name
    uint32_t r = esp_random() ^ (uint32_t)ESP.getEfuseMac() ^ micros();
    n = FIRST[r % NF];
  } while (n == s_name && NF > 1);
  return n;
}

void begin() {
  prefs.begin("pet", false);
  s_name = prefs.getString("name", "");
  s_born = prefs.getBool("born", false) && s_name.length();
  s_model = prefs.getUChar("model", 0) % MODELS;
  s_acc = prefs.getUChar("acc", ACC_AUTO);
  if (s_acc > ACC_NONE) s_acc = ACC_AUTO;
  s_base = prefs.getULong("base", 0);
}
uint32_t eaten() {
  uint32_t t = St::baseB + St::sessB;
  return t > s_base ? t - s_base : 0;
}
void wipe() {
  reset();
  s_model = 0;
  prefs.putUChar("model", 0);
  s_acc = ACC_AUTO;
  prefs.putUChar("acc", ACC_AUTO);
  s_base = St::baseB + St::sessB;
  prefs.putULong("base", s_base);
}
void reset() {
  prefs.putBool("born", false);
  prefs.remove("name");
  s_name = "";
  s_born = false;
}
uint8_t model() { return s_model; }
uint8_t accessory() { return s_acc; }
void setAccessory(uint8_t a) {
  s_acc = a > ACC_NONE ? ACC_AUTO : a;
  prefs.putUChar("acc", s_acc);
}
int look() {
  if (s_acc == ACC_NONE) return 0;
  int lv = level(eaten());
  return s_acc == ACC_AUTO ? lv : std::min((int)s_acc, lv);
}
void setModel(uint8_t m) {
  s_model = m % MODELS;
  prefs.putUChar("model", s_model);
}
bool needsBirth() { return !s_born; }

String hatch() {
  s_name = randomName();
  prefs.putString("name", s_name);
  prefs.putBool("born", true);
  s_born = true;
  return s_name;
}
const String& name() { return s_name; }

bool setName(const String& in) {
  String n;
  bool sp = false;
  for (size_t i = 0; i < in.length() && n.length() < 18; i++) {
    char c = in[i];
    if (c < 32 || c > 126) continue;  // ASCII only: the screen has no accented characters
    if (c == ' ') { if (!n.length() || sp) continue; sp = true; }
    else sp = false;
    n += c;
  }
  n.trim();
  if (!n.length()) return false;
  s_name = n;
  prefs.putString("name", s_name);
  prefs.putBool("born", true);
  s_born = true;
  return true;
}

// ---------- levels ----------
static const uint32_t LV_AT[] = {0, 100, 1000, 10000, 100000, 1000000};
static const char* const LV_PT[] = {"Filhote", "Comilao", "Cacador", "Guardiao", "Lenda", "Buraco negro"};
static const char* const LV_EN[] = {"Hatchling", "Muncher", "Hunter", "Guardian", "Legend", "Black hole"};
static const int NLV = 6;

int level(uint32_t total, float* frac) {
  int lv = 0;
  while (lv + 1 < NLV && total >= LV_AT[lv + 1]) lv++;
  if (frac) {
    if (lv + 1 >= NLV) *frac = 1;
    else *frac = (float)(total - LV_AT[lv]) / (float)(LV_AT[lv + 1] - LV_AT[lv]);
  }
  return lv + 1;
}
const char* levelName(int lv) { return T(LV_EN, LV_PT)[constrain(lv, 1, NLV) - 1]; }

// ---------- mood ----------
static Mood     s_mood = FELIZ;
static uint32_t lastQ = 0, lastB = 0, seenQ = 0, seenB = 0;
static uint32_t ring[60];      // cumulative blocks per second (last minute)
static uint32_t ringSec = 0;
static bool     ringInit = false;
static int      lastLevel = 0;
static uint32_t recordeUntil = 0, rajadaUntil = 0;
static uint32_t perMin = 0;

static int hourNow() {
  time_t t = time(nullptr);
  if (t < 1700000000) return -1;  // clock not synced yet
  struct tm tm;
  localtime_r(&t, &tm);
  return tm.tm_hour;
}

void update() {
  uint32_t now = millis();
  if (!ringInit) {
    ringInit = true;
    lastQ = lastB = now;
    seenQ = St::sessQ;
    seenB = St::sessB;
    for (auto& r : ring) r = seenB;
    lastLevel = level(eaten());
  }
  if (St::sessQ != seenQ) { seenQ = St::sessQ; lastQ = now; }
  if (St::sessB != seenB) { seenB = St::sessB; lastB = now; }

  uint32_t sec = now / 1000;
  while (ringSec < sec) { ringSec++; ring[ringSec % 60] = seenB; }
  perMin = seenB - ring[(ringSec + 1) % 60];
  if (perMin >= 15) rajadaUntil = now + 6000;

  int lv = level(eaten());
  if (lv > lastLevel) recordeUntil = now + 12000;
  lastLevel = lv;

  int h = hourNow();
  bool night = h >= 0 && h < 6;
  if (!WiFi.isConnected()) s_mood = SEMWIFI;
  else if (!St::enabled) s_mood = PAUSADO;
  else if ((int32_t)(recordeUntil - now) > 0) s_mood = RECORDE;
  else if ((int32_t)(rajadaUntil - now) > 0 && now - lastB < 6000) s_mood = RAJADA;
  else if (now - lastB < 4000 && St::sessB) s_mood = COMENDO;
  else if (night && now - lastQ > 10UL * 60UL * 1000UL) s_mood = DORMINDO;
  else if (now - lastQ > 15UL * 60UL * 1000UL) s_mood = TEDIO;
  else s_mood = FELIZ;
}

Mood mood() { return s_mood; }

const char* moodId(Mood m) {
  static const char* const ID[] = {"feliz", "comendo", "rajada", "tedio", "dormindo", "pausado", "semwifi", "recorde"};
  return ID[m];
}

String line() {
  switch (s_mood) {
    case COMENDO: {
      char d[60];
      St::lastBlocked(d, sizeof(d));
      return String(T("nom! ", "nhac! ")) + d;
    }
    case RAJADA:   return String(T("ad storm! ", "rajada de ads! ")) + perMin + T(" in 1 min", " em 1 min");
    case TEDIO:    return String(T("nobody is asking... ", "ninguem pergunta nada... ")) + (millis() - lastQ) / 60000 + " min";
    case DORMINDO: return T("zzz  quiet network", "zzz  rede quieta");
    case PAUSADO:  return T("day off. press [A] to wake me", "de folga. aperte [A] e eu volto");
    case SEMWIFI:  return T("where is the wi-fi? retrying", "cade o wi-fi? tentando de novo");
    case RECORDE: {
      int lv = level(eaten());
      return String(T("level up! Lv ", "subi para o Nv ")) + lv + ": " + levelName(lv) + "!";
    }
    default: {
      static const char* const EN[] = {"all clean around here", "watching the network", "no ad gets through", "belly full",
                                       "browse in peace"};
      static const char* const PT[] = {"tudo limpo por aqui", "de olho na rede", "nenhum anuncio passa", "barriga cheia",
                                       "pode navegar tranquilo"};
      return T(EN, PT)[(millis() / 9000) % 5];
    }
  }
}
}  // namespace Pet
