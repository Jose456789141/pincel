#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/NineSlice.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

using namespace geode::prelude;

enum Accion {
 MENU, DIBUJAR, BORRAR, BALDE, DESHACER,
 LIBRE, LINEA, RECT, CIRCULO, OVALO, TRIANGULO, ESFERA, CUBO, CILINDRO, DEGRADADO,
 TIPO, PREVIA, RELLENO, UNO, ACENTO, CURVA, COLOR, COLOR2, COPIAR, FONDO,
 VARIANTE_MENOS, VARIANTE_MAS, GUARDAR_PINCEL, CARGAR_PINCEL,
 CAPA_MENOS, CAPA_MAS, SUBIR, BAJAR, OPAC_MENOS, OPAC_MAS,
 ANIMAR, CUADRO_MENOS, CUADRO_MAS, DUPLICAR, PLAY, CEBOLLA,
 OPTIM, AUTOOPTIM, OPTIM_TODO, SEL_TODO,
 RANURA_MENOS, RANURA_MAS, GUARDAR, INSERTAR, VACIAR, A_TRIGGERS, TRIGGER,
 GIRAR_MENU, GIRAR_LIENZO, ENDEREZAR, SONIDO, TEMA,
 REHACER, DIFUMINAR, UNIR_AUTO, UNIR_ULTIMO, UNIR_CAPA, SEPARAR,
 FX_SOMBRA, FX_BORDE, FX_NEON, FX_GRIS, FX_INVERTIR, FX_TONO, FX_LUZ, FX_RUIDO, FX_PIXEL, FX_ESPEJOH, FX_ESPEJOV, FX_TEMBLOR,
 DIF_MODO, DIF_SUAVIZAR, DIF_DESENFOCAR,
 MODO3D, GIRO_MENOS, GIRO_MAS,
 LADO, GIRAR_TEXTO, CENTRAR, COL_ACENTO, COL_PANEL, COL_TEXTO,
 SON_EVENTO, SON_ARCHIVO, SON_PROBAR,
 APAGAR, CASILLA1, CASILLA2, CASILLA3, CASILLA4, REL_TRI, GRAD_SEL, GRAD_A, GRAD_B,
 MOLD_EMPUJAR, MOLD_INFLAR, MOLD_PINCHAR, MOLD_REMOLINO, PARALAX,
 PAG_ANT, PAG_SIG, EDIT_BARRA, LINK_MENU, T_MOVE, T_ALPHA, T_PULSE, T_ROTATE, T_TOGGLE, T_SCALE, T_SHAKE,
 CRISTAL, CARA_PINTAR, CARA_MOVER, BORDES, AUTO,
 INMORTAL, AUTOPASAR, LINK_SEL, GEMA, PASTEL, BARRA_MENOS, BARRA_MAS, TOQUE,
 J_COPIAR, J_PEGAR, J_DUPLICAR, J_BORRARSEL, J_DESEL, J_PLAY, J_ZOOMMAS, J_ZOOMMENOS,
 PESTANA = 200, FAMILIA = 250, PARAM = 300, TRIG = 400
};

// Triggers listos: nombre, objeto, propiedades extra y si necesitan un grupo
struct DatoTrigger { const char* nombre; int id; const char* extra; bool grupo; };
static const DatoTrigger TRIGGERS[] = {
 {"Move", 901, "10,1,28,30,29,0", true}, {"Alpha", 1007, "10,1,35,0.5", true}, {"Pulse", 1006, "52,1,45,0.3,46,0.3,47,0.3", true},
 {"Rotate", 1346, "10,2,68,360", true}, {"Scale", 2067, "10,1,150,1.5,151,1.5", true}, {"Follow", 1347, "10,2,72,1,73,1", true},
 {"Toggle", 1049, "56,0", true}, {"Spawn", 1268, "63,0", true}, {"Stop", 1616, "", true},
 {"Animar", 1585, "76,1", true}, {"Touch", 1595, "", true}, {"Contar", 1611, "77,1,80,1", true},
 {"Contar ya", 1811, "77,1,80,1", true}, {"Al morir", 1812, "56,1", true}, {"Colision", 1815, "56,1", true},
 {"Random", 1912, "10,50", true}, {"Sigue Y", 1814, "90,1,105,1", true}, {"Shake", 1520, "10,0.5,75,3", false},
 {"Zoom", 1913, "10,1,371,1.3", false}, {"Cam fija", 1914, "10,1", true}, {"Cam offset", 1916, "10,1,28,30,29,0", false},
 {"Girar cam", 2015, "10,1,68,15", false}, {"Velocidad", 1935, "120,0.5", false}, {"Gravedad", 2066, "148,0.5", false},
 {"Reversa", 1917, "", false}, {"Ocultar cubo", 1612, "", false}, {"Mostrar cubo", 1613, "", false},
 {"Sin efecto BG", 1819, "", false}, {"Con efecto BG", 1818, "", false}, {"Fin nivel", 3600, "", false}
};
static const int TOTAL_TRIGGERS = sizeof(TRIGGERS) / sizeof(TRIGGERS[0]);

// Un objeto guardado, separado en pares clave/valor
using Campos = std::vector<std::pair<std::string, std::string>>;
static Campos leerCampos(std::string const& s) {
 std::stringstream ss(s);
 std::string k, v;
 Campos c;
 while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) c.push_back({k, v});
 return c;
}
static std::string escribirCampos(Campos const& c) {
 std::string s;
 for (auto& p : c) {
  if (!s.empty()) s += ",";
  s += p.first + "," + p.second;
 }
 return s;
}
static std::string campo(Campos const& c, const char* k) {
 for (auto& p : c) if (p.first == k) return p.second;
 return "";
}
static void ponerCampo(Campos& c, const char* k, std::string const& v) {
 for (auto& p : c) if (p.first == k) { p.second = v; return; }
 c.push_back({k, v});
}
static int entero(std::string const& s) { return static_cast<int>(std::strtol(s.c_str(), nullptr, 10)); }
static std::vector<int> gruposDe(Campos const& c) {
 std::stringstream ss(campo(c, "57"));
 std::string g;
 std::vector<int> r;
 while (std::getline(ss, g, '.')) r.push_back(entero(g));
 return r;
}

// Boton del mod, barra y toque: van por encima de los menus del juego
class CapaFlotante : public CCLayer {
public:
 std::function<bool(CCPoint)> empezar;
 std::function<void(CCPoint)> mover;
 std::function<void()> terminar;
 static CapaFlotante* create() {
  auto r = new CapaFlotante();
  if (r->init()) { r->autorelease(); return r; }
  delete r;
  return nullptr;
 }
 bool init() override {
  if (!CCLayer::init()) return false;
  this->setTouchEnabled(true);
  return true;
 }
 void registerWithTouchDispatcher() override {
  CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
 }
 bool ccTouchBegan(CCTouch* t, CCEvent*) override { return empezar && empezar(t->getLocation()); }
 void ccTouchMoved(CCTouch* t, CCEvent*) override { if (mover) mover(t->getLocation()); }
 void ccTouchEnded(CCTouch*, CCEvent*) override { if (terminar) terminar(); }
 void ccTouchCancelled(CCTouch*, CCEvent*) override { if (terminar) terminar(); }
};

enum Param {
 P_TAM, P_OPAC, P_SEPAR, P_SEPAZAR, P_DISP, P_INI, P_MED, P_FIN, P_PREDIC, P_OBJS,
 P_ROT, P_TAMV, P_MATIZ, P_SATUR, P_BRILLO, P_TOL, P_SOLAPE, P_FPS,
 P_ESCALA, P_TRANSP, P_VOL, P_SENS, P_ZOOM, P_PASOS, P_LUZ, P_GIRO, P_INCL,
 P_REDONDO, P_ESPACIO, P_TEXTO, P_TONOSON, P_MAXOBJ, P_CALIDAD, P_FUERZA, P_CAPAGRAD, P_TOTAL
};
struct Rango { const char* nombre; float min, max, paso; };
static const Rango RANGOS[P_TOTAL] = {
 {"Tam", 0.05f, 3.f, 0.05f}, {"Opac", 0.05f, 1.f, 0.05f}, {"Separ", 0.1f, 5.f, 0.1f},
 {"Sep azar", 0, 100, 5}, {"Dispersa", 0, 100, 5}, {"Inicio", 0.05f, 3.f, 0.05f},
 {"Medio", 0.05f, 3.f, 0.05f}, {"Final", 0.05f, 3.f, 0.05f}, {"Predic", 0, 100, 5},
 {"Objs", 0, 300, 5}, {"Rot azar", 0, 100, 5}, {"Tam azar", 0, 100, 5},
 {"Matiz", 0, 100, 5}, {"Satur", 0, 100, 5}, {"Brillo", 0, 100, 5},
 {"Toler", 0.5f, 8.f, 0.5f}, {"Solape", 1.f, 2.f, 0.25f}, {"FPS", 1, 30, 1},
 {"Botones", 0.7f, 1.15f, 0.05f}, {"Panel", 0.2f, 1.f, 0.1f}, {"Volumen", 0, 1, 0.1f},
 {"Sensib", 0.5f, 3.f, 0.1f}, {"Zoom", 0.1f, 4.f, 0.05f}, {"Pasos", 3, 24, 1},
 {"Luz", 0, 360, 15}, {"Giro 3D", 0, 360, 5}, {"Inclina", -60, 60, 5},
 {"Redondo", 0, 12, 1}, {"Espacio", 0.9f, 1.4f, 0.05f}, {"Letra", 0.6f, 1.3f, 0.05f}, {"Tono son", 0.5f, 2.f, 0.1f},
 {"Max obj", 100, 1500, 100}, {"Calidad", 1, 8, 1}, {"Fuerza", 5, 100, 5}, {"Capa grad", 1, 14, 1}
};

// 10 familias x 12 variantes = 120 pinceles
struct Familia { const char* nombre; int tipo; float separ, sepAzar, disp, rot, tamv, opac, matiz, brillo, ini, med, fin; };
static const Familia FAMILIAS[10] = {
 {"Vector",   0, 0.6f, 0,  0,  0,   0,  1.f,   0,  0,  1.f,  1.f, 1.f},
 {"Grafito",  0, 0.8f, 30, 10, 100, 25, 0.6f,  0,  20, 0.6f, 1.f, 0.6f},
 {"Boceto",   0, 0.9f, 20, 5,  10,  10, 0.5f,  0,  10, 0.3f, 1.f, 0.3f},
 {"Aerograf", 1, 1.4f, 20, 10, 0,   10, 0.4f,  0,  0,  1.f,  1.f, 1.f},
 {"Tinta",    0, 0.5f, 0,  0,  0,   0,  1.f,   0,  0,  0.2f, 1.f, 0.2f},
 {"Marcador", 0, 0.7f, 0,  0,  0,   0,  0.7f,  0,  0,  1.f,  1.f, 1.f},
 {"Carbon",   0, 0.7f, 50, 25, 100, 50, 0.75f, 0,  30, 1.f,  1.f, 0.8f},
 {"Acuarela", 1, 1.6f, 40, 20, 50,  30, 0.35f, 10, 10, 0.8f, 1.f, 0.8f},
 {"Textura",  0, 2.0f, 80, 70, 100, 60, 0.9f,  10, 25, 1.f,  1.f, 1.f},
 {"Brillo",   2, 1.3f, 10, 5,  0,   10, 0.8f,  0,  10, 0.5f, 1.f, 0.5f}
};

struct Boton {
 CCMenuItemSpriteExtra* item;
 NineSlice* caja;
 CCLabelBMFont* label;
 int pestana;
 int accion;
 CCLabelBMFont* desc = nullptr;
 CCSprite* icono = nullptr;
 int iconoDe = -1;
 int estilo = -1;
};
struct Cara { CCPoint p[3]; int c1, c2; };
struct Franja { float x0, x1, y0, y1; };
struct Muestra { CCPoint pos; float escala; };
// Un paso del historial: lo que se creo y lo que se quito (para deshacer y rehacer)
struct Quitado { std::string datos; Ref<GameObject> viejo; };
struct Paso { std::vector<Ref<GameObject>> creados; std::vector<Quitado> quitados; };

static const char* SONIDOS[] = {"counter003.ogg", "playSound_01.ogg", "quitSound_01.ogg", "gold01.ogg", "gold02.ogg",
 "crystal01.ogg", "reward01.ogg", "buyItem01.ogg", "buyItem03.ogg", "door001.ogg", "highscoreGet02.ogg", "explode_11.ogg",
 "achievement_01.ogg", "chestClick.ogg", "chestLand.ogg", "chestOpen01.ogg", "chest07.ogg", "chest08.ogg",
 "secretKey.ogg", "unlockPath.ogg", "magicExplosion.ogg", "endStart_02.ogg"};
static const int TOTAL_SONIDOS = sizeof(SONIDOS) / sizeof(SONIDOS[0]);
static const char* EVENTOS[] = {"Boton", "Pestana", "Activar", "Trazo", "Deshacer", "Guardar", "Poner", "Magia"};

static void agregarFranja(std::vector<Franja>& lista, Franja n) {
 for (auto& f : lista) {
  if (std::abs(f.y1 - n.y0) < 0.1f && std::abs(f.x0 - n.x0) < 1.f && std::abs(f.x1 - n.x1) < 1.f) {
   f.y1 = n.y1;
   return;
  }
 }
 lista.push_back(n);
}

class $modify(MiEditor, EditorUI) {
 struct Fields {
  bool listo = false, dibujar = false, borrar = false, balde = false, copiando = false;
  bool gesto = false, horizontal = false, abierto = false, girarLienzo = true;
  bool animar = false, play = false, cebolla = true, fondoElegido = false;
  bool optimizar = false, relleno = false, autoOptim = false, uno = false, acento = false, previa = true;
  int pestana = 0, capa = 0, forma = 0, tipo = 0, cuadros = 1;
  int tema = 0, sonido = 1, param = P_TAM, familia = 0, variante = 2, curva = 0, ranura = 0, toqueUI = 0;
  short capaEditor = -1;
  float tam = 0.2f, opPincel = 1.f, separ = 1.f, sepAzar = 0, disp = 0, ini = 2.f, med = 1.f, fin = 0.5f;
  float predic = 50, objetos = 0, varRot = 0, varTam = 0, matiz = 0, satur = 0, brillo = 0;
  float tol = 2.f, solape = 1.f, fps = 8, escala = 1.f, transp = 0.9f, volumen = 0.7f, sens = 1.6f;
  float zoom = 1.f, pasos = 10, luz = 135, giro3d = 35, incl = 25, sombra = 1.f, tiempo = 0, anguloRueda = 0;
  std::array<float, 99> opacidad{};
  std::array<int, 4> casillas{};
  int casilla = -1, gradSel = 0;
  bool relTri = false;
  std::unordered_set<int> canalesTrig;
  std::map<std::string, int> trigs;
  std::vector<std::pair<int, int>> grads;
  CCNode* fotos = nullptr;
  std::vector<Cara> caras;
  bool cristal = false, bordes = true, autobot = false, apretando = false;
  float antesX = 0.f;
  bool inmortal = false, pastel = true, toque = false, linkAbierto = false, linkVisible = false, cbsAntes = false;
  int huecos = 7;
  CCPoint barra = {0, 0}, agarre = {0, 0};
  CCNode* extras = nullptr;
  CCPoint flotante = {0, 0}, inicioToque = {0, 0}, centroPrevia = {0, 0};
  bool movido = false, editBarra = false;
  int pagina = 0, paginas = 1, hueco = -1;
  float altoBarra = 0.f;
  CCTouch* dedo1 = nullptr;
  CCTouch* dedo2 = nullptr;
  CCTouch* dedoUI = nullptr;
  CCTouch* dedoCopia = nullptr;
  CCPoint inicio, fin2, panelA, panelB;
  std::vector<CCPoint> trazo;
  std::vector<Ref<CCNode>> ocultos;
  std::vector<CCPoint> posiciones;
  std::vector<bool> visibles;
  std::vector<Paso> historial, futuro;
  bool difuminar = false, unirAuto = false, ladoIzq = false, textoGirado = true;
  int modoDif = 0, modo3d = 0, sonEvento = 0;
  float redondo = 8, espacio = 1.f, letra = 1.f, tonoSon = 1.f, maxObj = 800, calidad = 4, fuerza = 50, capaGrad = 9;
  float dx = 0, dy = 0;
  CCPoint ultimoUI;
  std::array<int, 8> sonPropio{};
  ccColor3B acentoPropio = {120, 130, 255}, panelColor = {22, 22, 30}, textoColor = {235, 235, 240};
  std::vector<Boton> botones;
  CCNode* raiz = nullptr;
  CCMenu* menu = nullptr;
  CCDrawNode* panel = nullptr;
  CCDrawNode* barras = nullptr;
  CCDrawNode* muestra = nullptr;
  CCDrawNode* vista = nullptr;
  CCLabelBMFont* estado = nullptr;
  CCLabelBMFont* textoBarras = nullptr;
  CCLabelBMFont* textoSlider = nullptr;
  ccColor3B color = {255, 255, 255};
  ccColor3B color2 = {40, 40, 90};
  ccColor3B fondo = {40, 125, 255};
  std::mt19937 azar{std::random_device{}()};
 };

 bool esInmortal() { return m_fields->inmortal; }

 float* valor(int p) {
  auto f = m_fields.self();
  float* v[P_TOTAL] = {&f->tam, &f->opPincel, &f->separ, &f->sepAzar, &f->disp, &f->ini, &f->med, &f->fin,
   &f->predic, &f->objetos, &f->varRot, &f->varTam, &f->matiz, &f->satur, &f->brillo, &f->tol, &f->solape,
   &f->fps, &f->escala, &f->transp, &f->volumen, &f->sens, &f->zoom, &f->pasos, &f->luz, &f->giro3d, &f->incl,
   &f->redondo, &f->espacio, &f->letra, &f->tonoSon, &f->maxObj, &f->calidad, &f->fuerza, &f->capaGrad};
  return v[p];
 }

 // ================= Interfaz =================
 bool init(LevelEditorLayer* nivel) {
  if (!EditorUI::init(nivel)) return false;
  auto f = m_fields.self();
  for (int i = 0; i < 99; i++) {
   f->opacidad[i] = Mod::get()->getSavedValue<float>(clave(fmt::format("op{}", i)), 1.f);
  }
  f->cuadros = Mod::get()->getSavedValue<int>(clave("cuadros"), 1);
  f->tema = Mod::get()->getSavedValue<int>("tema", 0);
  f->sonido = Mod::get()->getSavedValue<int>("sonido", 1);
  f->escala = Mod::get()->getSavedValue<float>("escala", 1.f);
  f->transp = Mod::get()->getSavedValue<float>("transp", 0.9f);
  f->volumen = Mod::get()->getSavedValue<float>("volumen", 0.7f);
  f->sens = Mod::get()->getSavedValue<float>("sens", 1.6f);
  f->horizontal = Mod::get()->getSavedValue<bool>("horizontal", false);
  for (int p : {P_REDONDO, P_ESPACIO, P_TEXTO, P_TONOSON, P_MAXOBJ, P_CALIDAD, P_FUERZA, P_CAPAGRAD}) {
   *valor(p) = Mod::get()->getSavedValue<float>(fmt::format("aj{}", p), *valor(p));
  }
  f->ladoIzq = Mod::get()->getSavedValue<bool>("ladoIzq", false);
  f->textoGirado = Mod::get()->getSavedValue<bool>("textoGirado", true);
  f->unirAuto = Mod::get()->getSavedValue<bool>("unirAuto", false);
  f->dx = Mod::get()->getSavedValue<float>("dx", 0.f);
  f->dy = Mod::get()->getSavedValue<float>("dy", 0.f);
  for (int i = 0; i < 8; i++) f->sonPropio[i] = Mod::get()->getSavedValue<int>(fmt::format("son{}", i), i);
  f->acentoPropio = leerColor("cAcento", f->acentoPropio);
  f->panelColor = leerColor("cPanel", f->panelColor);
  f->textoColor = leerColor("cTexto", f->textoColor);

  for (int i = 0; i < 4; i++) f->casillas[i] = Mod::get()->getSavedValue<int>(fmt::format("cas{}", i), 0);
  {
   std::stringstream ss(Mod::get()->getSavedValue<std::string>(clave("trigs"), ""));
   int id; std::string k;
   while (ss >> id >> k) { f->trigs[k] = id; f->canalesTrig.insert(id); }
   std::stringstream sg(Mod::get()->getSavedValue<std::string>(clave("grads"), ""));
   int a, b;
   while (sg >> a >> b) f->grads.push_back({a, b});
  }

  {
   std::stringstream sf(Mod::get()->getSavedValue<std::string>(clave("caras"), ""));
   Cara k;
   while (sf >> k.p[0].x >> k.p[0].y >> k.p[1].x >> k.p[1].y >> k.p[2].x >> k.p[2].y >> k.c1 >> k.c2) f->caras.push_back(k);
  }

  f->raiz = CCNode::create();
  this->addChild(f->raiz, 200);
  f->panel = CCDrawNode::create();
  f->raiz->addChild(f->panel, 0);
  f->muestra = CCDrawNode::create();
  f->raiz->addChild(f->muestra, 1);
  f->barras = CCDrawNode::create();
  f->raiz->addChild(f->barras, 1);
  f->fotos = CCNode::create();
  f->raiz->addChild(f->fotos, 4);
  f->menu = CCMenu::create();
  f->menu->setPosition({0, 0});
  f->raiz->addChild(f->menu, 2);
  f->extras = CCNode::create();
  f->raiz->addChild(f->extras, 5);
  {
   auto capa = CapaFlotante::create();
   capa->empezar = [this](CCPoint p) { return empezarFlotante(p); };
   capa->mover = [this](CCPoint p) { moverUI(p); };
   capa->terminar = [this]() { soltarUI(); };
   f->raiz->addChild(capa, 10);
  }
  f->estado = texto3(0.33f);
  f->textoBarras = texto3(0.25f);
  f->textoSlider = texto3(0.32f);

  {
   int def[10] = {DIBUJAR, BORRAR, BALDE, DIFUMINAR, DESHACER, REHACER, APAGAR, J_COPIAR, J_PEGAR, J_DUPLICAR};
   for (int i = 0; i < 10; i++) crear(-1, Mod::get()->getSavedValue<int>(fmt::format("q{}", i), def[i]));
   auto win = CCDirector::get()->getWinSize();
   f->flotante = CCPoint{Mod::get()->getSavedValue<float>("bx", 150.f), Mod::get()->getSavedValue<float>("by", win.height - 75)};
   f->barra = CCPoint{Mod::get()->getSavedValue<float>("barx", win.width / 2), Mod::get()->getSavedValue<float>("bary", m_toolbarHeight + 24)};
   f->huecos = Mod::get()->getSavedValue<int>("huecos", 7);
   f->toque = Mod::get()->getSavedValue<bool>("toque", false);
   f->pastel = Mod::get()->getSavedValue<bool>("pastel", true);
   f->pestana = 0;
  }
  for (int a : {PAG_ANT, PAG_SIG}) crear(-4, a);
  crear(-5, LINK_MENU);
  for (int a : {UNIR_AUTO, UNIR_ULTIMO, LINK_SEL, UNIR_CAPA, SEPARAR}) crear(-6, a);
  for (int a : {CASILLA1, CASILLA2, CASILLA3, CASILLA4}) crear(-3, a);
  for (int i = 0; i < 6; i++) crear(-2, PESTANA + i);
  auto grupo = [this](int p, std::initializer_list<int> lista) { for (int a : lista) crear(p, a); };
  auto P = [](int p) { return PARAM + p; };
  grupo(0, {TIPO, P(P_TAM), P(P_OPAC), P(P_SEPAR), P(P_SEPAZAR), P(P_DISP), P(P_PREDIC), P(P_OBJS), PREVIA});
  for (int i = 0; i < 10; i++) crear(1, FAMILIA + i);
  grupo(1, {VARIANTE_MENOS, VARIANTE_MAS, GUARDAR_PINCEL, CARGAR_PINCEL});
  grupo(2, {LIBRE, LINEA, RECT, CIRCULO, OVALO, TRIANGULO, RELLENO, REL_TRI, UNO});
  grupo(3, {COLOR, COLOR2, COPIAR, FONDO});
  grupo(4, {P(P_ROT), P(P_TAMV), P(P_MATIZ), P(P_SATUR), P(P_BRILLO), P(P_DISP)});
  grupo(5, {ACENTO, CURVA, P(P_INI), P(P_MED), P(P_FIN)});
  grupo(6, {CAPA_MENOS, CAPA_MAS, OPAC_MENOS, OPAC_MAS, SUBIR, BAJAR});
  grupo(7, {ANIMAR, CUADRO_MENOS, CUADRO_MAS, DUPLICAR, PLAY, P(P_FPS), CEBOLLA});
  grupo(8, {OPTIM, AUTOOPTIM, OPTIM_TODO, SEL_TODO, P(P_TOL), P(P_SOLAPE)});
  grupo(9, {ESFERA, CUBO, CILINDRO, DEGRADADO, MODO3D, COLOR, COLOR2, P(P_PASOS), P(P_LUZ), P(P_GIRO), P(P_INCL), P(P_CAPAGRAD), GRAD_SEL, GRAD_A, GRAD_B, PARALAX});
  grupo(10, {RANURA_MENOS, RANURA_MAS, GUARDAR, INSERTAR, VACIAR, SEL_TODO, A_TRIGGERS, TRIGGER});
  grupo(11, {GIRAR_LIENZO, GIRO_MENOS, GIRO_MAS, ENDEREZAR, P(P_SENS), P(P_ZOOM), GIRAR_MENU, LADO, GIRAR_TEXTO, CENTRAR, P(P_ESCALA), P(P_ESPACIO)});
  grupo(12, {FX_SOMBRA, FX_BORDE, FX_NEON, FX_GRIS, FX_INVERTIR, FX_TONO, FX_LUZ, FX_RUIDO, FX_PIXEL, FX_ESPEJOH, FX_ESPEJOV, FX_TEMBLOR,
   P(P_FUERZA), P(P_LUZ), P(P_CALIDAD), UNIR_AUTO, UNIR_ULTIMO, UNIR_CAPA, SEPARAR,
   BALDE, REL_TRI, MOLD_EMPUJAR, MOLD_INFLAR, MOLD_PINCHAR, MOLD_REMOLINO, PARALAX, GRAD_A, GRAD_B});
  grupo(15, {BALDE, RELLENO, REL_TRI, TRIANGULO, LIBRE, COLOR, P(P_TAM), P(P_SOLAPE)});
  grupo(16, {MOLD_EMPUJAR, MOLD_INFLAR, MOLD_PINCHAR, MOLD_REMOLINO, P(P_TAM), P(P_FUERZA)});
  grupo(13, {DIFUMINAR, DIF_MODO, DIF_SUAVIZAR, DIF_DESENFOCAR, P(P_FUERZA), P(P_TAM), P(P_CALIDAD), P(P_MAXOBJ)});
  grupo(14, {TEMA, COL_ACENTO, COL_PANEL, COL_TEXTO, P(P_REDONDO), P(P_TEXTO), P(P_TRANSP), SONIDO, P(P_VOL), P(P_TONOSON),
   SON_EVENTO, SON_ARCHIVO, SON_PROBAR});

  grupo(19, {GEMA, CRISTAL, PASTEL, CARA_PINTAR, CARA_MOVER, BORDES, COLOR, COLOR2, P(P_CAPAGRAD), GRAD_SEL, GRAD_A, GRAD_B});
  grupo(20, {TRIGGER, A_TRIGGERS, PARALAX});
  for (int i = 0; i < TOTAL_TRIGGERS; i++) crear(20, TRIG + i);
  grupo(18, {AUTOPASAR, INMORTAL, AUTO, TOQUE, EDIT_BARRA, BARRA_MENOS, BARRA_MAS, J_COPIAR, J_PEGAR, J_DUPLICAR,
   J_BORRARSEL, J_DESEL, J_PLAY, J_ZOOMMAS, J_ZOOMMENOS, LINK_SEL, UNIR_AUTO, UNIR_ULTIMO, UNIR_CAPA, SEPARAR, APAGAR});

  f->listo = true;
  actualizar();
  this->schedule(schedule_selector(MiEditor::cadaCuadro));
  return true;
 }

 CCLabelBMFont* texto3(float escala) {
  auto t = CCLabelBMFont::create("-", "bigFont.fnt");
  t->setScale(escala);
  m_fields->raiz->addChild(t, 3);
  return t;
 }

 void crear(int pestana, int accion) {
  auto nodo = CCNode::create();
  nodo->setContentSize({64.f, 24.f});
  auto caja = NineSlice::create("GJ_button_01.png");
  caja->setContentSize({64.f, 24.f});
  caja->setPosition({32.f, 12.f});
  nodo->addChild(caja);
  auto label = CCLabelBMFont::create("-", "bigFont.fnt");
  label->setPosition({32.f, 13.f});
  nodo->addChild(label, 1);
  auto desc = CCLabelBMFont::create(" ", "chatFont.fnt");
  nodo->addChild(desc, 1);
  auto item = CCMenuItemSpriteExtra::create(nodo, this, menu_selector(MiEditor::alBoton));
  item->setTag(accion);
  m_fields->menu->addChild(item);
  m_fields->botones.push_back({item, caja, label, pestana, accion, desc});
 }

 ccColor3B leerColor(const char* k, ccColor3B def) {
  int v = Mod::get()->getSavedValue<int>(k, (def.r << 16) | (def.g << 8) | def.b);
  return {static_cast<GLubyte>((v >> 16) & 255), static_cast<GLubyte>((v >> 8) & 255), static_cast<GLubyte>(v & 255)};
 }
 void guardarColor(const char* k, ccColor3B c) { Mod::get()->setSavedValue<int>(k, (c.r << 16) | (c.g << 8) | c.b); }

 ccColor3B acentoTema() {
  static const ccColor3B temas[] = {{255, 205, 20}, {40, 220, 255}, {255, 90, 180}, {110, 240, 90}, {240, 240, 245},
   {255, 120, 50}, {170, 110, 255}, {255, 70, 70}};
  int t = m_fields->tema % 9;
  return t == 8 ? m_fields->acentoPropio : temas[t];
 }

 // Rectangulo con esquinas redondeadas
 void cajita(CCDrawNode* d, CCPoint a, CCPoint b, ccColor4F relleno, ccColor4F borde) {
  float r = std::max(0.f, std::min({m_fields->redondo, (b.x - a.x) / 2, (b.y - a.y) / 2}));
  CCPoint centros[4] = {{b.x - r, b.y - r}, {a.x + r, b.y - r}, {a.x + r, a.y + r}, {b.x - r, a.y + r}};
  std::vector<CCPoint> v;
  for (int c = 0; c < 4; c++) {
   for (int i = 0; i <= 5; i++) {
    float g = (c * 90.f + i * 18.f) * 0.0174533f;
    v.push_back(CCPoint{centros[c].x + std::cos(g) * r, centros[c].y + std::sin(g) * r});
    if (r <= 0.f) break;
   }
  }
  d->drawPolygon(v.data(), static_cast<unsigned int>(v.size()), relleno, 0.6f, borde);
 }

 std::string siNo(const char* nombre, bool v) { return fmt::format("{} {}", nombre, v ? "SI" : "NO"); }

 std::string conValor(int p) {
  float v = *valor(p);
  if (p == P_OBJS && v < 1) return "Objs auto";
  if (RANGOS[p].paso < 1.f) return fmt::format("{} {:.2f}", RANGOS[p].nombre, v);
  return fmt::format("{} {}", RANGOS[p].nombre, static_cast<int>(std::round(v)));
 }

 std::string texto(int a) {
  auto f = m_fields.self();
  static const char* tabs[] = {"Pincel", "Dibujo", "Efectos", "Nivel", "Triggers", "Ajustes"};
  static const char* tipos[] = {"Normal", "Difuso", "Glow"};
  static const char* sonidos[] = {"Mudo", "Son Suave", "Son Arcade", "Son Cofre", "Son Magia", "Son Retro", "Son Propio"};
  static const char* temas[] = {"Amarillo", "Cian", "Rosa", "Verde", "Blanco", "Naranja", "Violeta", "Rojo", "Propio"};
  if (a >= TRIG) return a - TRIG < TOTAL_TRIGGERS ? TRIGGERS[a - TRIG].nombre : "";
  if (a >= PARAM) return conValor(a - PARAM);
  if (a >= FAMILIA) return FAMILIAS[a - FAMILIA].nombre;
  if (a >= PESTANA) return tabs[a - PESTANA];
  switch (a) {
   case MENU: return f->abierto ? "Cerrar" : "Menu";
   case DIBUJAR: return "Dibujar";
   case BORRAR: return "Borrar";
   case BALDE: return "Balde";
   case DESHACER: return "Deshacer";
   case LIBRE: return "Libre";
   case LINEA: return "Linea";
   case RECT: return "Rect";
   case CIRCULO: return "Circulo";
   case OVALO: return "Ovalo";
   case TRIANGULO: return "Triang";
   case ESFERA: return "Esfera";
   case CUBO: return "Cubo";
   case CILINDRO: return "Cilindro";
   case DEGRADADO: return "Degradado";
   case TIPO: return tipos[f->tipo];
   case PREVIA: return siNo("Previa", f->previa);
   case RELLENO: return siNo("Relleno", f->relleno);
   case UNO: return siNo("1 objeto", f->uno);
   case ACENTO: return siNo("Acento", f->acento);
   case CURVA: return "Curva >";
   case COLOR: return "Color 1";
   case COLOR2: return "Color 2";
   case COPIAR: return "Copiar";
   case FONDO: return "Fondo";
   case VARIANTE_MENOS: return "Var -";
   case VARIANTE_MAS: return "Var +";
   case GUARDAR_PINCEL: return "Guardar mio";
   case CARGAR_PINCEL: return "Usar mio";
   case CAPA_MENOS: return "Capa -";
   case CAPA_MAS: return "Capa +";
   case OPAC_MENOS: return "Opac -";
   case OPAC_MAS: return "Opac +";
   case SUBIR: return "Subir";
   case BAJAR: return "Bajar";
   case ANIMAR: return siNo("Animar", f->animar);
   case CUADRO_MENOS: return "Cuadro -";
   case CUADRO_MAS: return "Cuadro +";
   case DUPLICAR: return "Duplicar";
   case PLAY: return f->play ? "Parar" : "Play";
   case CEBOLLA: return siNo("Cebolla", f->cebolla);
   case OPTIM: return siNo("Optim", f->optimizar);
   case AUTOOPTIM: return siNo("Auto", f->autoOptim);
   case OPTIM_TODO: return "Optim todo";
   case SEL_TODO: return "Selec todo";
   case RANURA_MENOS: return "Ranura -";
   case RANURA_MAS: return "Ranura +";
   case GUARDAR: return fmt::format("Guardar {}", f->ranura + 1);
   case INSERTAR: return fmt::format("Poner {}", f->ranura + 1);
   case VACIAR: return "Vaciar";
   case A_TRIGGERS: return "Crear trig";
   case TRIGGER: return "Trig color";
   case GIRAR_MENU: return f->horizontal ? "Horizont" : "Vertical";
   case GIRAR_LIENZO: return siNo("Rotar", f->girarLienzo);
   case ENDEREZAR: return "Enderezar";
   case SONIDO: return sonidos[f->sonido % 7];
   case TEMA: return temas[f->tema % 9];
   case REHACER: return "Rehacer";
   case DIFUMINAR: return "Difuminar";
   case UNIR_AUTO: return siNo("Auto unir", f->unirAuto);
   case UNIR_ULTIMO: return "Unir trazo";
   case UNIR_CAPA: return "Unir capa";
   case SEPARAR: return "Separar";
   case FX_SOMBRA: return "Sombra";
   case FX_BORDE: return "Borde";
   case FX_NEON: return "Neon";
   case FX_GRIS: return "Grises";
   case FX_INVERTIR: return "Invertir";
   case FX_TONO: return "Cambiar tono";
   case FX_LUZ: return "Aclarar";
   case FX_RUIDO: return "Ruido";
   case FX_PIXEL: return "Mosaico";
   case FX_ESPEJOH: return "Espejo H";
   case FX_ESPEJOV: return "Espejo V";
   case FX_TEMBLOR: return "Temblor";
   case DIF_MODO: {
    static const char* modos[] = {"Mezclar", "Empujar", "Inflar", "Pinchar", "Remolino", "Glow"};
    return modos[f->modoDif % 6];
   }
   case DIF_SUAVIZAR: return "Suavizar";
   case DIF_DESENFOCAR: return "Desenfocar";
   case MODO3D: return f->modo3d ? "Con objetos" : "Gradiente";
   case GIRO_MENOS: return "Girar -15";
   case GIRO_MAS: return "Girar +15";
   case LADO: return f->ladoIzq ? "Lado izq" : "Lado der";
   case GIRAR_TEXTO: return siNo("Acostado", f->textoGirado);
   case CENTRAR: return "Centrar";
   case COL_ACENTO: return "Mi acento";
   case COL_PANEL: return "Color panel";
   case COL_TEXTO: return "Color letra";
   case SON_EVENTO: return EVENTOS[f->sonEvento];
   case SON_ARCHIVO: return fmt::format("Audio {}", f->sonPropio[f->sonEvento] + 1);
   case SON_PROBAR: return "Probar";
   case APAGAR: return "Apagar todo";
   case CASILLA1: case CASILLA2: case CASILLA3: case CASILLA4:
    return f->casillas[a - CASILLA1] ? "" : fmt::format("+{}", a - CASILLA1 + 1);
   case REL_TRI: return siNo("Triangulos", f->relTri);
   case GRAD_SEL: return f->grads.empty() ? "Sin grad" : fmt::format("Grad {}/{}", f->gradSel % f->grads.size() + 1, f->grads.size());
   case GRAD_A: return "Grad color A";
   case GRAD_B: return "Grad color B";
   case MOLD_EMPUJAR: return "Empujar";
   case MOLD_INFLAR: return "Inflar";
   case MOLD_PINCHAR: return "Pinchar";
   case MOLD_REMOLINO: return "Remolino";
   case PARALAX: return "Paralax";
   case PAG_ANT: return "<";
   case PAG_SIG: return ">";
   case EDIT_BARRA: return f->editBarra ? "Listo (barra)" : "Editar barra";
   case LINK_MENU: return "Unir";
   case T_MOVE: return "Trigger Move";
   case T_ALPHA: return "Trigger Alpha";
   case T_PULSE: return "Trigger Pulse";
   case T_ROTATE: return "Trigger Rotate";
   case T_TOGGLE: return "Trigger Toggle";
   case T_SCALE: return "Trigger Scale";
   case T_SHAKE: return "Trigger Shake";
   case CRISTAL: return siNo("Cristal", f->cristal);
   case CARA_PINTAR: return "Pintar cara";
   case CARA_MOVER: return "Mover punta";
   case BORDES: return siNo("Bordes", f->bordes);
   case AUTO: return siNo("Saltar solo", f->autobot);
   case INMORTAL: return siNo("Inmortal", f->inmortal);
   case AUTOPASAR: return siNo("Auto pasar", f->autobot && f->inmortal);
   case LINK_SEL: return "Unir selec";
   case GEMA: return "Gema lista";
   case PASTEL: return f->pastel ? "Tono pastel" : "Mis colores";
   case BARRA_MENOS: return "Hueco -";
   case BARRA_MAS: return "Hueco +";
   case TOQUE: return siNo("Toque ya", f->toque);
   case J_COPIAR: return "Copiar obj";
   case J_PEGAR: return "Pegar";
   case J_DUPLICAR: return "Clonar";
   case J_BORRARSEL: return "Borrar sel";
   case J_DESEL: return "Soltar sel";
   case J_PLAY: return "Probar nivel";
   case J_ZOOMMAS: return "Zoom +";
   case J_ZOOMMENOS: return "Zoom -";
   default: return "";
  }
 }

 bool encendido(int a) {
  auto f = m_fields.self();
  if (a >= TRIG) return false;
  if (a >= PARAM) return f->param == a - PARAM;
  if (a >= FAMILIA) return f->familia == a - FAMILIA;
  if (a >= PESTANA) return f->pestana == a - PESTANA;
  if (a >= LIBRE && a <= DEGRADADO) return f->forma == a - LIBRE;
  switch (a) {
   case DIBUJAR: return f->dibujar;
   case DIFUMINAR: return f->difuminar;
   case UNIR_AUTO: return f->unirAuto;
   case BORRAR: return f->borrar;
   case BALDE: return f->balde;
   case COPIAR: return f->copiando;
   case PREVIA: return f->previa;
   case RELLENO: return f->relleno;
   case REL_TRI: return f->relTri;
   case CRISTAL: return f->cristal;
   case BORDES: return f->bordes;
   case AUTO: return f->autobot;
   case INMORTAL: return f->inmortal;
   case AUTOPASAR: return f->autobot && f->inmortal;
   case PASTEL: return f->pastel;
   case TOQUE: return f->toque;
   case EDIT_BARRA: return f->editBarra;
   case CARA_PINTAR: return f->difuminar && f->modoDif == 6;
   case CARA_MOVER: return f->difuminar && f->modoDif == 7;
   case MOLD_EMPUJAR: case MOLD_INFLAR: case MOLD_PINCHAR: case MOLD_REMOLINO:
    return f->difuminar && f->modoDif == a - MOLD_EMPUJAR + 1;
   case CASILLA1: case CASILLA2: case CASILLA3: case CASILLA4: return f->casilla == a - CASILLA1;
   case UNO: return f->uno;
   case ACENTO: return f->acento;
   case ANIMAR: return f->animar;
   case PLAY: return f->play;
   case CEBOLLA: return f->cebolla;
   case OPTIM: return f->optimizar;
   case AUTOOPTIM: return f->autoOptim;
   case GIRAR_LIENZO: return f->girarLienzo;
   default: return false;
  }
 }

 // En vertical los botones se giran 90 grados y forman columnas a la derecha
 char const* descripcion(int a) {
  if (a >= TRIG) return a - TRIG < TOTAL_TRIGGERS && TRIGGERS[a - TRIG].grupo ? "Seleccion o capa" : "Efecto de nivel";
  if (a >= PARAM) return "Elegi y desliza arriba";
  switch (a) {
   case DIBUJAR: return "Trazos a mano hechos de objetos";
   case BORRAR: return "Pasa el dedo para borrar";
   case BALDE: return "Rellena zonas cerradas";
   case REL_TRI: return "Rellena con triangulos";
   case COLOR: return "Elegi el color del pincel";
   case GUARDAR: return "Guarda con sus colores";
   case INSERTAR: return "Pone lo guardado";
   case A_TRIGGERS: return "Un trigger por color";
   case T_MOVE: case T_ALPHA: case T_PULSE: case T_ROTATE: case T_TOGGLE: case T_SCALE: case T_SHAKE:
    return "Usa la seleccion o la capa";
   case PARALAX: return "Profundidad al jugar";
   case EDIT_BARRA: return "Toca un hueco y una tarjeta";
   case CRISTAL: return "Rodea una forma con el dedo";
   case CARA_PINTAR: return "Usa Color 1 y Color 2";
   case CARA_MOVER: return "Arrastra una esquina";
   case AUTO: return "Salta al probar";
   case AUTOPASAR: return "Salta solo y no muere";
   case INMORTAL: return "No morir al probar";
   case GEMA: return "La figura de la foto";
   case PASTEL: return "Rosa y lila, o Color 1 y 2";
   case TOQUE: return "Sin retraso al dibujar";
   case MOLD_EMPUJAR: case MOLD_INFLAR: case MOLD_PINCHAR: case MOLD_REMOLINO: return "Arrastra para deformar";
   default: return "Toca para usar";
  }
 }

 char const* textura(int a) {
  if (a >= TRIG) return "GJ_plusBtn_001.png";
  switch (a) {
   case DIBUJAR: return "GJ_paintBtn_001.png";
   case BORRAR: case VACIAR: case J_BORRARSEL: return "GJ_trashBtn_001.png";
   case DESHACER: return "GJ_undoBtn_001.png";
   case REHACER: return "GJ_redoBtn_001.png";
   case COLOR: case COLOR2: case BALDE: case FONDO: case COL_ACENTO: case COL_PANEL: case COL_TEXTO: return "GJ_colorBtn_001.png";
   case APAGAR: return "GJ_closeBtn_001.png";
   case GUARDAR: case INSERTAR: case GEMA: return "GJ_plusBtn_001.png";
   case J_COPIAR: case J_PEGAR: case J_DUPLICAR: case DUPLICAR: return "GJ_duplicateBtn_001.png";
   case J_DESEL: return "GJ_deleteBtn_001.png";
   case J_PLAY: case PLAY: case AUTOPASAR: case AUTO: return "GJ_playEditorBtn_001.png";
   case J_ZOOMMAS: return "GJ_zoomInBtn_001.png";
   case J_ZOOMMENOS: return "GJ_zoomOutBtn_001.png";
   case LINK_MENU: case LINK_SEL: case UNIR_AUTO: case UNIR_ULTIMO: case UNIR_CAPA: return "gj_linkBtn_001.png";
   case SEPARAR: return "gj_linkBtnOff_001.png";
   case INMORTAL: return "GJ_heartIcon_001.png";
   case FX_ESPEJOH: return "edit_flipXBtn_001.png";
   case FX_ESPEJOV: return "edit_flipYBtn_001.png";
   case GIRO_MENOS: return "edit_ccwBtn_001.png";
   case GIRO_MAS: return "edit_cwBtn_001.png";
   case SUBIR: return "edit_upBtn_001.png";
   case BAJAR: return "edit_downBtn_001.png";
   default: return "GJ_optionsBtn_001.png";
  }
 }

 // Da forma a un boton: tamano, textura del juego, icono y textos
 // forma: 0 normal, 1 tarjeta con descripcion, 2 cuadrado de la barra
 void vestir(Boton& b, CCSize t, int forma) {
  auto f = m_fields.self();
  auto nodo = b.caja->getParent();
  nodo->setContentSize(t);
  b.item->setContentSize(t);
  nodo->setPosition({t.width / 2, t.height / 2});
  bool on = encendido(b.accion);
  // Verde = normal, celeste = activo, gris = pestana sin elegir
  int estilo = on ? 1 : (b.pestana == -2 ? 2 : 0);
  if (b.estilo != estilo) {
   static char const* const ARCHIVOS[] = {"GJ_button_01.png", "GJ_button_02.png", "GJ_button_04.png"};
   b.caja->removeFromParent();
   b.caja = NineSlice::create(ARCHIVOS[estilo]);
   nodo->addChild(b.caja, 0);
   b.estilo = estilo;
  }
  float s = t.height < 30 ? 0.55f : 0.7f;
  b.caja->setScale(s);
  b.caja->setContentSize({t.width / s, t.height / s});
  b.caja->setAnchorPoint({0.5f, 0.5f});
  b.caja->setPosition({t.width / 2, t.height / 2});
  if (b.iconoDe != b.accion) {
   if (b.icono) b.icono->removeFromParent();
   b.icono = nullptr;
   b.iconoDe = b.accion;
   if (b.accion >= TRIG || (b.accion < PARAM && !(b.accion >= PESTANA && b.accion < PESTANA + 20))) {
    if (auto marco = CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(textura(b.accion))) {
     b.icono = CCSprite::createWithSpriteFrame(marco);
     if (b.icono) nodo->addChild(b.icono, 1);
    }
   }
  }
  bool cuadrado = forma == 2, tarjeta = forma == 1;
  float margen = 5.f;
  if (b.icono) {
   auto tam = b.icono->getContentSize();
   b.icono->setScale((cuadrado ? 21.f : 19.f) / std::max({1.f, tam.width, tam.height}));
   b.icono->setPosition(cuadrado ? CCPoint{t.width / 2, t.height - 14} : CCPoint{14.f, t.height / 2});
   b.icono->setVisible(true);
   if (!cuadrado) margen = 26.f;
  }
  b.label->setString(texto(b.accion).c_str());
  b.label->setColor({255, 255, 255});
  if (cuadrado) {
   b.label->limitLabelWidth(t.width - 6, 0.25f * f->letra, 0.08f);
   b.label->setAnchorPoint({0.5f, 0.5f});
   b.label->setPosition({t.width / 2, 8.f});
  } else {
   b.label->limitLabelWidth(t.width - margen - 5, 0.34f * f->letra, 0.1f);
   b.label->setAnchorPoint({tarjeta ? 0.f : 0.5f, 0.5f});
   b.label->setPosition({tarjeta ? margen : margen + (t.width - margen - 4) / 2, tarjeta ? t.height - 11 : t.height / 2 + 1});
  }
  b.desc->setVisible(tarjeta);
  if (tarjeta) {
   b.desc->setString(descripcion(b.accion));
   b.desc->setAnchorPoint({0.f, 0.5f});
   b.desc->setColor({255, 255, 255});
   b.desc->limitLabelWidth(t.width - margen - 5, 0.45f, 0.1f);
   b.desc->setPosition({margen, 10.f});
  }
 }

 void actualizar() {
  auto f = m_fields.self();
  auto win = CCDirector::get()->getWinSize();
  static std::vector<std::vector<int>> const CATS = {{0, 1, 4, 5}, {19, 2, 3, 15, 6}, {12, 13, 16}, {9, 10, 7, 8}, {20}, {18, 11, 14}};
  static char const* const NOMBRES[] = {"Pincel", "Dibujo", "Efectos", "Nivel", "Triggers", "Ajustes"};
  int cat = f->pestana % 6;
  bool conPrevia = f->previa || cat == 3;
  float W = std::min(440.f, win.width - 40), H = win.height - 78;
  CCPoint a = {std::max(0.f, (win.width - W) / 2 + f->dx), std::max(0.f, 8.f + f->dy)};
  CCPoint b2 = a + CCPoint{W, H};
  float lado = 92.f, ancho = (W - lado - 18) / 2;
  float arriba = b2.y - 26 - (conPrevia ? 86.f : 0.f);
  int filas = std::max(1, static_cast<int>((arriba - a.y - 28) / 36.f));
  f->centroPrevia = CCPoint{a.x + lado + (W - lado) / 2, b2.y - 66};

  std::vector<size_t> tarjetas;
  std::unordered_set<int> vistos;
  for (int p : CATS[cat]) {
   for (size_t i = 0; i < f->botones.size(); i++) {
    if (f->botones[i].pestana == p && vistos.insert(f->botones[i].accion).second) tarjetas.push_back(i);
   }
  }
  int porPagina = filas * 2;
  f->paginas = std::max(1, (static_cast<int>(tarjetas.size()) + porPagina - 1) / porPagina);
  f->pagina = (f->pagina + f->paginas) % f->paginas;

  int q = 0, t = 0;
  for (size_t i = 0; i < f->botones.size(); i++) {
   auto& b = f->botones[i];
   bool ver = f->abierto;
   CCPoint pos = {0, 0};
   if (b.pestana == -1) {
    float e = std::min(1.f, (win.width - 50) / (f->huecos * 44.f));
    ver = q < f->huecos;
    vestir(b, {42.f, 36.f}, 2);
    if (f->editBarra && f->hueco == static_cast<int>(i)) b.caja->setColor({255, 140, 140});
    else b.caja->setColor({255, 255, 255});
    b.item->setScale(e);
    b.item->m_baseScale = e;
    pos = CCPoint{f->barra.x + (q++ - (f->huecos - 1) / 2.f) * 44.f * e, f->barra.y};
   } else if (b.pestana == -3) {
    int n = b.accion - CASILLA1;
    ver = !f->abierto && activo();
    vestir(b, {50.f, 24.f}, 0);
    if (b.icono) b.icono->setVisible(false);
    pos = CCPoint{f->horizontal ? win.width - 172.f : 172.f, win.height / 2 + (1.5f - n) * 30.f - 10.f};
   } else if (b.pestana == -2) {
    int n = t++;
    vestir(b, {lado - 12, 30.f}, 0);
    b.label->setString(NOMBRES[n]);
    pos = CCPoint{a.x + lado / 2, b2.y - 40 - n * 34.f};
   } else if (b.pestana == -4) {
    ver = f->abierto && f->paginas > 1;
    vestir(b, {50.f, 20.f}, 0);
    if (b.icono) b.icono->setVisible(false);
    pos = CCPoint{b2.x - (b.accion == PAG_ANT ? 88.f : 32.f), a.y + 14};
   } else if (b.pestana == -5) {
    ver = hayLink();
    vestir(b, {46.f, 22.f}, 0);
    if (b.icono) b.icono->setVisible(false);
    if (ver) pos = posLink() + CCPoint{0, 30};
   } else if (b.pestana == -6) {
    ver = f->linkAbierto && hayLink();
    vestir(b, {90.f, 26.f}, 0);
    int n = b.accion == UNIR_AUTO ? 0 : b.accion == UNIR_ULTIMO ? 1 : b.accion == LINK_SEL ? 2 : b.accion == UNIR_CAPA ? 3 : 4;
    if (ver) pos = posLink() + CCPoint{75.f, 58.f - n * 28.f};
   } else {
    auto it = std::find(tarjetas.begin(), tarjetas.end(), i);
    int n = it == tarjetas.end() ? -1 : static_cast<int>(it - tarjetas.begin()) - f->pagina * porPagina;
    ver = f->abierto && n >= 0 && n < porPagina;
    if (ver) {
     vestir(b, {ancho, 33.f}, 1);
     pos = CCPoint{a.x + lado + ancho / 2 + (n % 2) * (ancho + 6), arriba - 18 - (n / 2) * 36.f};
    }
   }
   b.item->setVisible(ver);
   b.item->setEnabled(ver);
   b.item->setPosition(pos);
  }
  f->panel->clear();
  f->panelA = a;
  f->panelB = b2;
  if (f->abierto) {
   // Azul oscuro como la barra de construccion del juego
   cajita(f->panel, a, b2, {0.02f, 0.07f, 0.2f, std::max(0.85f, f->transp)}, {0.f, 0.f, 0.f, 1.f});
   cajita(f->panel, a + CCPoint{3, 3}, b2 - CCPoint{3, 3}, {0.f, 0.f, 0.f, 0.f}, {0.25f, 0.55f, 1.f, 0.9f});
   f->panel->drawSegment({a.x + lado, a.y + 10}, {a.x + lado, b2.y - 10}, 0.5f, {1.f, 1.f, 1.f, 0.15f});
   f->panel->drawSegment({a.x + lado + 8, b2.y - 20}, {b2.x - 10, b2.y - 20}, 0.5f, {1.f, 1.f, 1.f, 0.15f});
   // Agarradera para arrastrar el panel
   f->panel->drawSegment({a.x + W / 2 - 18, b2.y - 6}, {a.x + W / 2 + 18, b2.y - 6}, 2.f, {1.f, 1.f, 1.f, 0.4f});
  }

  std::string modo = f->dibujar ? "DIBUJANDO" : f->borrar ? "BORRANDO" : f->balde ? "BALDE" : f->difuminar ? (f->modoDif >= 1 && f->modoDif <= 4 ? "MOLDEANDO" : f->modoDif >= 6 ? "CRISTAL" : "DIFUMINANDO") : "";
  if (f->copiando) modo = "COPIAR COLOR";
  if (!modo.empty()) {
   modo += fmt::format("  {} {}  {} {}", f->animar ? "cuadro" : "capa", f->capa + 1,
    FAMILIAS[f->familia].nombre, f->variante + 1);
  }
  f->estado->setString(modo.c_str());
  f->estado->setColor(f->borrar ? ccColor3B{255, 110, 110} : acentoTema());
  f->estado->setPosition({win.width / 2, win.height - 34});
  dibujarBarras();
  dibujarPrevia();
 }

 // ---------- Deslizador, barras laterales y rueda ----------
 CCPoint puntoSlider(float v) {
  auto win = CCDirector::get()->getWinSize();
  return CCPoint{win.width / 2 - 100 + v * 200, win.height - 52};
 }

 CCPoint puntoBarra(int i, float v) {
  auto win = CCDirector::get()->getWinSize();
  float x = 18.f + i * 28.f;
  if (m_fields->horizontal) x = win.width - x;
  return CCPoint{x, win.height / 2 - 70 + v * 150};
 }

 int paramBarra(int i) { return i == 0 ? P_TAM : i == 1 ? P_OPAC : P_ZOOM; }
 CCPoint centroRueda() {
  auto win = CCDirector::get()->getWinSize();
  return CCPoint{m_fields->horizontal ? win.width - 122.f : 122.f, win.height / 2};
 }
 float proporcion(int p) {
  return std::clamp((*valor(p) - RANGOS[p].min) / (RANGOS[p].max - RANGOS[p].min), 0.f, 1.f);
 }

 void dibujarBarras() {
  auto f = m_fields.self();
  f->barras->clear();
  auto fl = f->flotante;
  dibujarExtras(fl);
  bool lados = activo() && !f->abierto;
  f->textoBarras->setVisible(lados);
  f->textoSlider->setVisible(f->abierto);
  auto c = ccc4FFromccc3B(acentoTema());
  ccColor4F oscuro = {0.f, 0.f, 0.f, 0.8f};
  if (f->abierto) {
   f->barras->drawSegment(puntoSlider(0), puntoSlider(1), 7.f, oscuro);
   f->barras->drawSegment(puntoSlider(0), puntoSlider(proporcion(f->param)), 3.f, c);
   f->barras->drawDot(puntoSlider(proporcion(f->param)), 9.f, c);
   f->textoSlider->setString(conValor(f->param).c_str());
   f->textoSlider->setPosition({puntoSlider(0.5f).x, puntoSlider(0).y - 16});
  }
  if (!lados) return;
  if (m_editorLayer->m_objectLayer) f->zoom = m_editorLayer->m_objectLayer->getScale();
  for (int i = 0; i < 3; i++) {
   float v = proporcion(paramBarra(i));
   f->barras->drawSegment(puntoBarra(i, 0), puntoBarra(i, 1), 6.f, oscuro);
   f->barras->drawSegment(puntoBarra(i, 0), puntoBarra(i, v), 3.f, c);
   f->barras->drawDot(puntoBarra(i, v), 9.f, c);
  }
  f->textoBarras->setString(f->horizontal ? "Zoom  Opac  Tam" : "Tam  Opac  Zoom");
  f->textoBarras->setColor(acentoTema());
  f->textoBarras->setPosition({puntoBarra(1, 0).x, puntoBarra(0, 0).y - 16});
  auto r = centroRueda();
  f->barras->drawDot(r, 30.f, c);
  f->barras->drawDot(r, 27.f, oscuro);
  float a = f->anguloRueda;
  f->barras->drawDot(CCPoint{r.x + std::cos(a) * 20, r.y + std::sin(a) * 20}, 6.f, c);
 }

 void ponerValor(int p, float proporcionNueva) {
  auto f = m_fields.self();
  auto& r = RANGOS[p];
  float v = r.min + std::clamp(proporcionNueva, 0.f, 1.f) * (r.max - r.min);
  v = std::clamp(std::round(v / r.paso) * r.paso, r.min, r.max);
  if (p == P_ZOOM) moverCamara(v, m_editorLayer->m_objectLayer->getRotation());
  *valor(p) = v;
 }

 // Zoom y giro alrededor del centro de la pantalla
 void moverCamara(float zoom, float giro) {
  auto win = CCDirector::get()->getWinSize();
  auto capa = m_editorLayer->m_objectLayer;
  CCPoint medio = {win.width / 2, win.height / 2};
  CCPoint centro = capa->convertToNodeSpace(medio);
  this->updateZoom(zoom);
  capa->setRotation(giro);
  capa->setPosition(capa->getPosition() + medio - capa->convertToWorldSpace(centro));
 }

 // Devuelve true si el toque era para la interfaz del mod
 bool tocarUI(CCPoint p) {
  auto f = m_fields.self();
  if (f->abierto) {
   CCPoint s = puntoSlider(0);
   if (p.x >= s.x - 14 && p.x <= s.x + 214 && std::abs(p.y - s.y) <= 13) { f->toqueUI = 1; return true; }
  }
  if (activo() && !f->abierto) {
   for (int i = 0; i < 3; i++) {
    CCPoint a = puntoBarra(i, 0), b = puntoBarra(i, 1);
    if (std::abs(p.x - a.x) <= 14 && p.y >= a.y - 12 && p.y <= b.y + 12) { f->toqueUI = 2 + i; return true; }
   }
   CCPoint r = centroRueda();
   if (ccpDistance(p, r) <= 36) {
    f->toqueUI = 5;
    f->ultimoUI = p;
    return true;
   }
  }
  if (f->abierto && p.x >= f->panelA.x && p.x <= f->panelB.x && p.y >= f->panelA.y && p.y <= f->panelB.y) {
   f->toqueUI = 6;
   f->ultimoUI = p;
   return true;
  }
  return false;
 }

 void moverUI(CCPoint p) {
  auto f = m_fields.self();
  if (f->toqueUI == 1) {
   ponerValor(f->param, (p.x - puntoSlider(0).x) / 200.f);
   actualizar();
  } else if (f->toqueUI >= 2 && f->toqueUI <= 4) {
   ponerValor(paramBarra(f->toqueUI - 2), (p.y - puntoBarra(0, 0).y) / 150.f);
   dibujarBarras();
   dibujarPrevia();
  } else if (f->toqueUI == 5) {
   // Arrastrar a la derecha o arriba gira
   float d = (p.x - f->ultimoUI.x) + (p.y - f->ultimoUI.y);
   f->ultimoUI = p;
   girarVista(d * 0.8f);
  } else if (f->toqueUI == 8) {
   auto win = CCDirector::get()->getWinSize();
   if (ccpDistance(p, f->inicioToque) > 8.f) f->movido = true;
   if (!f->movido) return;
   float medio = std::min(win.width - 50, f->huecos * 44.f) / 2;
   // Se deja siempre visible la agarradera
   f->barra = CCPoint{std::clamp(p.x + f->agarre.x, medio + 26, std::max(medio + 26, win.width - medio)), std::clamp(p.y, 20.f, win.height - 20)};
   actualizar();
  } else if (f->toqueUI == 7) {
   auto win = CCDirector::get()->getWinSize();
   if (ccpDistance(p, f->inicioToque) > 8.f) f->movido = true;
   if (!f->movido) return;
   f->flotante = CCPoint{std::clamp(p.x, 20.f, win.width - 20), std::clamp(p.y, 20.f, win.height - 20)};
   dibujarBarras();
  } else if (f->toqueUI == 6) {
   auto win = CCDirector::get()->getWinSize();
   f->dx = std::clamp(f->dx + p.x - f->ultimoUI.x, -win.width * 0.45f, win.width * 0.45f);
   f->dy = std::clamp(f->dy + p.y - f->ultimoUI.y, -win.height * 0.45f, win.height * 0.45f);
   f->ultimoUI = p;
   actualizar();
  }
 }

 void girarVista(float grados) {
  auto capa = m_editorLayer->m_objectLayer;
  m_fields->anguloRueda -= grados * 0.0174533f;
  moverCamara(capa->getScale(), capa->getRotation() + grados);
  dibujarBarras();
 }

 void soltarUI() {
  auto f = m_fields.self();
  f->dedoUI = nullptr;
  if (f->toqueUI == 8) {
   if (!f->movido) {
    f->editBarra = !f->editBarra;
    f->hueco = -1;
    if (f->editBarra) aviso("Toca un hueco de la barra y despues una accion");
   }
   Mod::get()->setSavedValue<float>("barx", f->barra.x);
   Mod::get()->setSavedValue<float>("bary", f->barra.y);
  }
  if (f->toqueUI == 9) alternarToque();
  if (f->toqueUI == 7) {
   if (!f->movido) f->abierto = !f->abierto;
   Mod::get()->setSavedValue<float>("bx", f->flotante.x);
   Mod::get()->setSavedValue<float>("by", f->flotante.y);
  }
  f->toqueUI = 0;
  Mod::get()->setSavedValue<float>("escala", f->escala);
  Mod::get()->setSavedValue<float>("transp", f->transp);
  Mod::get()->setSavedValue<float>("volumen", f->volumen);
  Mod::get()->setSavedValue<float>("sens", f->sens);
  guardarAjustes();
  actualizar();
 }

 void guardarAjustes() {
  auto f = m_fields.self();
  for (int p : {P_REDONDO, P_ESPACIO, P_TEXTO, P_TONOSON, P_MAXOBJ, P_CALIDAD, P_FUERZA, P_CAPAGRAD}) {
   Mod::get()->setSavedValue<float>(fmt::format("aj{}", p), *valor(p));
  }
  Mod::get()->setSavedValue<float>("dx", f->dx);
  Mod::get()->setSavedValue<float>("dy", f->dy);
  Mod::get()->setSavedValue<bool>("ladoIzq", f->ladoIzq);
  Mod::get()->setSavedValue<bool>("textoGirado", f->textoGirado);
  Mod::get()->setSavedValue<bool>("unirAuto", f->unirAuto);
 }

 // ---------- Vistas previas con los objetos reales ----------
 int objetoPincel() {
  auto f = m_fields.self();
  if (f->casilla >= 0 && f->casillas[f->casilla] > 0) return f->casillas[f->casilla];
  return m_selectedObjectIndex > 0 ? m_selectedObjectIndex : 211;
 }

 CCSprite* foto(int id, CCPoint pos, float ex, float ey, float giro, ccColor3B c, float op) {
  auto spr = GameObject::createWithKey(id);
  if (!spr) return nullptr;
  spr->setPosition(pos);
  spr->setScaleX(ex);
  spr->setScaleY(ey);
  spr->setRotation(giro);
  spr->setColor(c);
  spr->setOpacity(static_cast<GLubyte>(255 * std::clamp(op, 0.f, 1.f)));
  m_fields->fotos->addChild(spr);
  return spr;
 }

 void dibujarPrevia() {
  auto f = m_fields.self();
  f->muestra->clear();
  f->fotos->removeAllChildren();
  // Iconos de las 4 casillas
  if (!f->abierto && activo()) {
   for (auto& b : f->botones) {
    if (b.pestana != -3) continue;
    int id = f->casillas[b.accion - CASILLA1];
    if (id > 0) foto(id, b.item->getPosition(), 0.5f, 0.5f, 0.f, {255, 255, 255}, 1.f);
   }
  }
  bool galeria = f->pestana == 3;
  if (!f->abierto || (!galeria && !f->previa)) return;
  auto win = CCDirector::get()->getWinSize();
  float cx = f->centroPrevia.x;
  float cy = f->centroPrevia.y;
  cajita(f->muestra, {cx - 105, cy - 40}, {cx + 105, cy + 40}, {0.f, 0.f, 0.f, 0.85f}, ccc4FFromccc3B(acentoTema()));
  if (galeria) return previaGaleria({cx, cy});
  std::vector<CCPoint> curva;
  for (int i = 0; i <= 40; i++) curva.push_back(CCPoint{cx - 80 + i * 4.f, cy + std::sin(i / 40.f * 6.2831853f) * 16});
  std::mt19937 copia = f->azar;
  f->azar.seed(7);
  int n = 0;
  for (auto& m : muestras(curva)) {
   if (++n > 120) break;
   float e = m.escala;
   if (f->varTam > 0) e *= std::pow(3.f, azar() * f->varTam / 100.f);
   e = std::clamp(e, 0.05f, 1.2f);
   float giro = f->varRot > 0 ? azar() * 180.f * f->varRot / 100.f : 0.f;
   foto(objetoPincel(), m.pos, e, e, giro, hsvARGB(colorVariado()), f->opPincel * (f->tipo > 0 ? 0.6f : 1.f));
  }
  f->azar = copia;
 }

 // Dibuja en chiquito lo que hay guardado en la ranura elegida
 void previaGaleria(CCPoint centro) {
  auto f = m_fields.self();
  auto datos = Mod::get()->getSavedValue<std::string>(fmt::format("dib{}", f->ranura), "");
  struct Pieza { int id; float x, y, ex, ey, giro, h, s, v; int canal = 0; };
  std::map<int, ccColor3B> colores;
  {
   std::stringstream sc(Mod::get()->getSavedValue<std::string>(fmt::format("dibc{}", f->ranura), ""));
   int id, r, g, b, glow;
   float op;
   while (sc >> id >> r >> g >> b >> op >> glow) colores[id] = {static_cast<GLubyte>(r), static_cast<GLubyte>(g), static_cast<GLubyte>(b)};
  }
  std::vector<Pieza> piezas;
  std::stringstream ss(datos);
  std::string objeto;
  std::vector<Campos> degradados;
  std::map<int, CCPoint> esquinas;
  while (std::getline(ss, objeto, ';')) {
   auto c = leerCampos(objeto);
   if (campo(c, "1") == "2903") { degradados.push_back(c); continue; }
   CCPoint donde = {std::strtof(campo(c, "2").c_str(), nullptr), std::strtof(campo(c, "3").c_str(), nullptr)};
   for (int g : gruposDe(c)) esquinas[g] = donde;
   if (campo(c, "135") == "1") continue;
   std::stringstream so(objeto);
   std::string k, v;
   Pieza p = {0, 0, 0, 1, 1, 0, 0, 0, 1};
   while (std::getline(so, k, ',') && std::getline(so, v, ',')) {
    float n = std::strtof(v.c_str(), nullptr);
    if (k == "1") p.id = static_cast<int>(n);
    else if (k == "2") p.x = n;
    else if (k == "3") p.y = n;
    else if (k == "6") p.giro = n;
    else if (k == "21") p.canal = static_cast<int>(n);
    else if (k == "32") p.ex = p.ey = n;
    else if (k == "128") p.ex = n;
    else if (k == "129") p.ey = n;
    else if (k == "43") {
     std::stringstream sh(v);
     std::string a, b, c;
     std::getline(sh, a, 'a'); std::getline(sh, b, 'a'); std::getline(sh, c, 'a');
     p.h = std::strtof(a.c_str(), nullptr);
     p.s = std::clamp(std::strtof(b.c_str(), nullptr), 0.f, 1.f);
     p.v = std::clamp(std::strtof(c.c_str(), nullptr), 0.f, 1.f);
    }
   }
   if (p.id > 0) piezas.push_back(p);
  }
  if (piezas.empty() && esquinas.empty()) return;
  float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
  for (auto& e : esquinas) {
   x0 = std::min(x0, e.second.x); x1 = std::max(x1, e.second.x);
   y0 = std::min(y0, e.second.y); y1 = std::max(y1, e.second.y);
  }
  for (auto& p : piezas) {
   x0 = std::min(x0, p.x - 15 * std::abs(p.ex)); x1 = std::max(x1, p.x + 15 * std::abs(p.ex));
   y0 = std::min(y0, p.y - 15 * std::abs(p.ey)); y1 = std::max(y1, p.y + 15 * std::abs(p.ey));
  }
  float k = std::min({1.f, 190.f / std::max(1.f, x1 - x0), 70.f / std::max(1.f, y1 - y0)});
  auto caras = CCDrawNode::create();
  f->fotos->addChild(caras, -1);
  for (auto& d : degradados) {
   ccColor3B uno = {255, 255, 255}, dos = uno;
   if (colores.count(entero(campo(d, "21")))) uno = colores[entero(campo(d, "21"))];
   if (colores.count(entero(campo(d, "22")))) dos = colores[entero(campo(d, "22"))];
   std::vector<CCPoint> v;
   for (auto n : {"203", "204", "206", "205"}) {
    auto it = esquinas.find(entero(campo(d, n)));
    if (it == esquinas.end()) continue;
    CCPoint q = {centro.x + (it->second.x - (x0 + x1) / 2) * k, centro.y + (it->second.y - (y0 + y1) / 2) * k};
    if (v.empty() || ccpDistance(v.back(), q) > 0.1f) v.push_back(q);
   }
   ccColor4F medio = {(uno.r + dos.r) / 510.f, (uno.g + dos.g) / 510.f, (uno.b + dos.b) / 510.f, 1.f};
   if (v.size() >= 3) caras->drawPolygon(v.data(), static_cast<unsigned int>(v.size()), medio, 0.3f, {1.f, 1.f, 1.f, 0.8f});
  }
  size_t salto = piezas.size() / 500 + 1;
  for (size_t i = 0; i < piezas.size(); i += salto) {
   auto& p = piezas[i];
   CCPoint pos = {centro.x + (p.x - (x0 + x1) / 2) * k, centro.y + (p.y - (y0 + y1) / 2) * k};
   ccColor3B col = hsvARGB(p.h, p.s, p.v);
   auto it = colores.find(p.canal);
   // El HSV va sobre el color del canal; si el canal es blanco queda el HSV
   if (it != colores.end() && !(it->second.r == 255 && it->second.g == 255 && it->second.b == 255)) col = it->second;
   foto(p.id, pos, p.ex * k, p.ey * k, p.giro, col, 1.f);
  }
 }

 // ================= Botones =================
 void aviso(std::string const& t) { Notification::create(t.c_str())->show(); }
 bool activo() { return m_fields->dibujar || m_fields->borrar || m_fields->balde || m_fields->difuminar; }

 // Evento: 0 boton, 1 pestana, 2 activar, 3 trazo, 4 deshacer, 5 guardar, 6 poner, 7 magia
 void sonar(int evento, float velocidad = 1.f) {
  auto f = m_fields.self();
  if (f->sonido <= 0 || f->volumen <= 0) return;
  static const int packs[5][8] = {
   {0, 0, 1, 0, 2, 4, 5, 6},
   {1, 7, 4, 0, 9, 10, 11, 12},
   {13, 14, 15, 13, 2, 6, 16, 5},
   {5, 18, 19, 5, 18, 17, 20, 12},
   {3, 8, 4, 3, 9, 10, 20, 21}
  };
  int cual = f->sonido == 6 ? f->sonPropio[evento] : packs[(f->sonido - 1) % 5][evento];
  float vol = f->volumen * (evento == 3 ? 0.35f : 1.f);
  FMODAudioEngine::sharedEngine()->playEffect(SONIDOS[cual % TOTAL_SONIDOS], velocidad * f->tonoSon, 0.f, vol);
 }

 void usarPincel() {
  auto f = m_fields.self();
  auto& b = FAMILIAS[f->familia];
  static const float tamanos[] = {0.08f, 0.15f, 0.25f, 0.4f, 0.6f, 0.9f};
  bool suave = f->variante >= 6;
  f->tam = tamanos[f->variante % 6];
  f->tipo = b.tipo;
  f->separ = b.separ * (suave ? 1.4f : 1.f);
  f->opPincel = std::clamp(b.opac * (suave ? 0.6f : 1.f), 0.05f, 1.f);
  f->sepAzar = b.sepAzar;
  f->disp = b.disp;
  f->varRot = b.rot;
  f->varTam = b.tamv;
  f->matiz = b.matiz;
  f->brillo = b.brillo;
  f->satur = 0;
  f->acento = b.ini != 1.f || b.fin != 1.f;
  f->ini = b.ini;
  f->med = b.med;
  f->fin = b.fin;
 }

 void pincelPropio(bool guardar) {
  auto f = m_fields.self();
  if (!guardar && !Mod::get()->getSavedValue<bool>("mio", false)) return aviso("Todavia no guardaste uno");
  for (int p = P_TAM; p <= P_BRILLO; p++) {
   auto k = fmt::format("mio{}", p);
   if (guardar) Mod::get()->setSavedValue<float>(k, *valor(p));
   else *valor(p) = Mod::get()->getSavedValue<float>(k, *valor(p));
  }
  if (guardar) {
   Mod::get()->setSavedValue<bool>("mio", true);
   Mod::get()->setSavedValue<bool>("mioAcento", f->acento);
   Mod::get()->setSavedValue<int>("mioTipo", f->tipo);
  } else {
   f->acento = Mod::get()->getSavedValue<bool>("mioAcento", false);
   f->tipo = Mod::get()->getSavedValue<int>("mioTipo", 0);
  }
 }

 void elegirColor(ccColor3B actual, int cual) {
  auto popup = ColorPickPopup::create(actual);
  popup->setCallback([this, cual](ccColor4B const& c) {
   ccColor3B nuevo = {c.r, c.g, c.b};
   if (cual == 1) m_fields->color = nuevo;
   if (cual == 2) m_fields->color2 = nuevo;
   if (cual == 4) { m_fields->acentoPropio = nuevo; m_fields->tema = 8; guardarColor("cAcento", nuevo); Mod::get()->setSavedValue<int>("tema", 8); }
   if (cual == 5) { m_fields->panelColor = nuevo; guardarColor("cPanel", nuevo); }
   if (cual == 6) { m_fields->textoColor = nuevo; guardarColor("cTexto", nuevo); }
   if ((cual == 7 || cual == 8) && !m_fields->grads.empty()) {
    auto par = m_fields->grads[m_fields->gradSel % m_fields->grads.size()];
    prepararCanal(cual == 7 ? par.first : par.second, nuevo, 1.f, false);
    m_editorLayer->updateGradientLayers();
   }
   if (cual == 3) {
    m_fields->fondo = nuevo;
    m_fields->fondoElegido = true;
    prepararCanal(1000, nuevo, 1.f, false);
   }
   actualizar();
  });
  popup->show();
 }

 void alBoton(CCObject* sender) {
  int a = static_cast<CCNode*>(sender)->getTag();
  auto f = m_fields.self();
  int evento = 0;
  if (f->editBarra) {
   for (size_t i = 0; i < f->botones.size(); i++) {
    auto& b = f->botones[i];
    if (b.item != sender) continue;
    if (b.pestana == -1) {
     f->hueco = static_cast<int>(i);
     f->abierto = true;
     return actualizar();
    }
    if (b.pestana >= 0 && a != EDIT_BARRA && (a < PARAM || a >= TRIG) && !(a >= PESTANA && a < PARAM) && f->hueco >= 0) {
     int n = 0;
     for (int j = 0; j < f->hueco; j++) if (f->botones[j].pestana == -1) n++;
     f->botones[f->hueco].accion = a;
     f->botones[f->hueco].item->setTag(a);
     Mod::get()->setSavedValue<int>(fmt::format("q{}", n), a);
     f->hueco = -1;
     return actualizar();
    }
   }
  }
  if (a >= TRIG) { if (a - TRIG < TOTAL_TRIGGERS) triggerDe(a - TRIG); evento = 6; }
  else if (a >= PARAM) f->param = a - PARAM;
  else if (a >= FAMILIA) { f->familia = a - FAMILIA; usarPincel(); }
  else if (a >= PESTANA) { f->pagina = 0; f->pestana = a - PESTANA; evento = 1; }
  else if (a >= LIBRE && a <= DEGRADADO) f->forma = a - LIBRE;
  else switch (a) {
   case MENU: f->abierto = !f->abierto; evento = 2; break;
   case DIBUJAR: cambiarModo(!f->dibujar, false, false); evento = 2; break;
   case DIFUMINAR: cambiarModo(false, false, false, !f->difuminar); evento = 2; break;
   case REHACER: rehacer(); evento = 4; break;
   case UNIR_AUTO: f->unirAuto = !f->unirAuto; break;
   case UNIR_ULTIMO: unirUltimo(); evento = 7; break;
   case UNIR_CAPA: unirLista(objetivos(), true); evento = 7; break;
   case SEPARAR: unirLista(objetivos(), false); evento = 7; break;
   case FX_SOMBRA: case FX_BORDE: case FX_NEON: fxCopias(a); evento = 7; break;
   case FX_GRIS: case FX_INVERTIR: case FX_TONO: case FX_LUZ: case FX_RUIDO:
   case FX_PIXEL: case FX_ESPEJOH: case FX_ESPEJOV: case FX_TEMBLOR: fxCambio(a); evento = 7; break;
   case DIF_MODO: f->modoDif = (f->modoDif + 1) % 6; break;
   case MOLD_EMPUJAR: case MOLD_INFLAR: case MOLD_PINCHAR: case MOLD_REMOLINO: {
    int modo = a - MOLD_EMPUJAR + 1;
    bool prender = !(f->difuminar && f->modoDif == modo);
    f->modoDif = modo;
    cambiarModo(false, false, false, prender);
    evento = 2;
    break;
   }
   case PARALAX: crearParalax(); evento = 7; break;
   case PAG_ANT: f->pagina--; break;
   case PAG_SIG: f->pagina++; break;
   case EDIT_BARRA:
    f->editBarra = !f->editBarra;
    f->hueco = -1;
    if (f->editBarra) aviso("Toca un hueco de arriba y despues una tarjeta");
    break;
   case CRISTAL:
    f->cristal = !f->cristal;
    if (f->cristal) { f->forma = 0; cambiarModo(true, false, false); evento = 2; }
    else cambiarModo(false, false, false);
    break;
   case CARA_PINTAR: case CARA_MOVER: {
    int modo = a == CARA_PINTAR ? 6 : 7;
    bool prender = !(f->difuminar && f->modoDif == modo);
    f->modoDif = modo;
    cambiarModo(false, false, false, prender);
    evento = 2;
    break;
   }
   case BORDES: f->bordes = !f->bordes; break;
   case AUTO: f->autobot = !f->autobot; if (!f->autobot) soltarSalto(); break;
   case LINK_MENU: f->linkAbierto = !f->linkAbierto; evento = 2; break;
   case LINK_SEL: unirSeleccion(); evento = 7; break;
   case INMORTAL: f->inmortal = !f->inmortal; break;
   case AUTOPASAR: {
    bool prender = !(f->autobot && f->inmortal);
    f->autobot = f->inmortal = prender;
    if (!prender) soltarSalto();
    else aviso("Dale a probar el nivel");
    break;
   }
   case GEMA: crearGema(); evento = 7; break;
   case PASTEL: f->pastel = !f->pastel; Mod::get()->setSavedValue<bool>("pastel", f->pastel); break;
   case BARRA_MENOS: case BARRA_MAS:
    f->huecos = std::clamp(f->huecos + (a == BARRA_MAS ? 1 : -1), 3, 10);
    Mod::get()->setSavedValue<int>("huecos", f->huecos);
    break;
   case TOQUE: alternarToque(); break;
   case J_COPIAR: this->doCopyObjects(false); break;
   case J_PEGAR: this->doPasteObjects(false); break;
   case J_DUPLICAR: this->onDuplicate(nullptr); break;
   case J_BORRARSEL: this->onDeleteSelected(nullptr); break;
   case J_DESEL: this->deselectAll(); break;
   case J_PLAY: cambiarModo(false, false, false); f->abierto = false; this->onPlaytest(nullptr); break;
   case J_ZOOMMAS: this->zoomIn(nullptr); break;
   case J_ZOOMMENOS: this->zoomOut(nullptr); break;
   case APAGAR: apagarTodo(); evento = 2; break;
   case CASILLA1: case CASILLA2: case CASILLA3: case CASILLA4: usarCasilla(a - CASILLA1); break;
   case REL_TRI: f->relTri = !f->relTri; if (f->relTri) f->relleno = true; break;
   case GRAD_SEL: if (!f->grads.empty()) f->gradSel = (f->gradSel + 1) % static_cast<int>(f->grads.size()); break;
   case GRAD_A: case GRAD_B:
    registrarSeleccion();
    if (f->grads.empty()) aviso("Crea un degradado o selecciona su trigger");
    else {
     auto par = f->grads[f->gradSel % f->grads.size()];
     auto accion = m_editorLayer->m_effectManager->getColorAction(a == GRAD_A ? par.first : par.second);
     elegirColor(accion ? accion->m_color : f->color, a == GRAD_A ? 7 : 8);
    }
    break;
   case DIF_SUAVIZAR: suavizar(objetivos()); evento = 7; break;
   case DIF_DESENFOCAR: fxCopias(a); evento = 7; break;
   case MODO3D: f->modo3d = 1 - f->modo3d; break;
   case GIRO_MENOS: girarVista(-15.f); break;
   case GIRO_MAS: girarVista(15.f); break;
   case LADO: f->ladoIzq = !f->ladoIzq; f->dx = f->dy = 0; guardarAjustes(); break;
   case GIRAR_TEXTO: f->textoGirado = !f->textoGirado; f->dx = f->dy = 0; guardarAjustes(); break;
   case CENTRAR: f->dx = f->dy = 0; guardarAjustes(); break;
   case COL_ACENTO: elegirColor(f->acentoPropio, 4); break;
   case COL_PANEL: elegirColor(f->panelColor, 5); break;
   case COL_TEXTO: elegirColor(f->textoColor, 6); break;
   case SON_EVENTO: f->sonEvento = (f->sonEvento + 1) % 8; break;
   case SON_ARCHIVO:
    f->sonPropio[f->sonEvento] = (f->sonPropio[f->sonEvento] + 1) % TOTAL_SONIDOS;
    Mod::get()->setSavedValue<int>(fmt::format("son{}", f->sonEvento), f->sonPropio[f->sonEvento]);
    f->sonido = 6;
    Mod::get()->setSavedValue<int>("sonido", 6);
    evento = f->sonEvento;
    break;
   case SON_PROBAR: evento = f->sonEvento; break;
   case BORRAR: cambiarModo(false, !f->borrar, false); evento = 2; break;
   case BALDE: cambiarModo(false, false, !f->balde); evento = 2; break;
   case DESHACER: deshacer(); evento = 4; break;
   case TIPO: f->tipo = (f->tipo + 1) % 3; break;
   case PREVIA: f->previa = !f->previa; break;
   case RELLENO: f->relleno = !f->relleno; break;
   case UNO: f->uno = !f->uno; break;
   case ACENTO: f->acento = !f->acento; break;
   case CURVA: {
    static const float curvas[4][3] = {{2, 1, 0.5f}, {0.5f, 1, 2}, {2, 0.5f, 2}, {0.2f, 1, 0.2f}};
    f->curva = (f->curva + 1) % 4;
    f->ini = curvas[f->curva][0];
    f->med = curvas[f->curva][1];
    f->fin = curvas[f->curva][2];
    f->acento = true;
    break;
   }
   case COLOR: elegirColor(f->color, 1); break;
   case COLOR2: elegirColor(f->color2, 2); break;
   case FONDO: elegirColor(f->fondo, 3); break;
   case COPIAR: f->copiando = !f->copiando; break;
   case VARIANTE_MENOS: f->variante = (f->variante + 11) % 12; usarPincel(); break;
   case VARIANTE_MAS: f->variante = (f->variante + 1) % 12; usarPincel(); break;
   case GUARDAR_PINCEL: pincelPropio(true); evento = 5; break;
   case CARGAR_PINCEL: pincelPropio(false); break;
   case CAPA_MENOS: case CUADRO_MENOS: f->capa = std::max(f->capa - 1, 0); break;
   case CAPA_MAS: f->capa = std::min(f->capa + 1, 98); break;
   case CUADRO_MAS:
    f->capa = std::min(f->capa + 1, 98);
    if (f->capa >= f->cuadros) {
     f->cuadros = f->capa + 1;
     Mod::get()->setSavedValue<int>(clave("cuadros"), f->cuadros);
    }
    break;
   case OPAC_MENOS: opacidadCapa(-0.1f); break;
   case OPAC_MAS: opacidadCapa(0.1f); break;
   case SUBIR: moverCapa(1); break;
   case BAJAR: moverCapa(-1); break;
   case ANIMAR:
    f->animar = !f->animar;
    f->play = false;
    if (f->animar && f->capa >= f->cuadros) f->capa = f->cuadros - 1;
    break;
   case DUPLICAR: duplicar(); break;
   case PLAY:
    if (!f->animar) aviso("Primero activa Animar");
    else { f->play = !f->play; f->tiempo = 0.f; }
    break;
   case CEBOLLA: f->cebolla = !f->cebolla; break;
   case OPTIM: f->optimizar = !f->optimizar; break;
   case AUTOOPTIM: f->autoOptim = !f->autoOptim; break;
   case OPTIM_TODO: optimizarTodo(); evento = 7; break;
   case SEL_TODO: seleccionarTodo(); break;
   case RANURA_MENOS: f->ranura = (f->ranura + 7) % 8; break;
   case RANURA_MAS: f->ranura = (f->ranura + 1) % 8; break;
   case GUARDAR: guardarDibujo(); evento = 5; break;
   case INSERTAR: insertarDibujo(); evento = 6; break;
   case VACIAR: Mod::get()->setSavedValue<std::string>(fmt::format("dib{}", f->ranura), ""); aviso("Ranura vacia"); break;
   case A_TRIGGERS: crearTriggers(); evento = 7; break;
   case TRIGGER: triggerActual(); evento = 6; break;
   case GIRAR_MENU:
    f->horizontal = !f->horizontal;
    Mod::get()->setSavedValue<bool>("horizontal", f->horizontal);
    break;
   case GIRAR_LIENZO: f->girarLienzo = !f->girarLienzo; break;
   case ENDEREZAR: enderezar(); break;
   case SONIDO:
    f->sonido = (f->sonido + 1) % 7;
    Mod::get()->setSavedValue<int>("sonido", f->sonido);
    evento = 5;
    break;
   case TEMA:
    f->tema = (f->tema + 1) % 9;
    Mod::get()->setSavedValue<int>("tema", f->tema);
    break;
   default: break;
  }
  if (a == UNIR_AUTO) guardarAjustes();
  sonar(evento);
  actualizar();
 }

 // ================= Casillas y apagado =================
 void usarCasilla(int i) {
  auto f = m_fields.self();
  int barra = m_selectedObjectIndex > 0 ? m_selectedObjectIndex : 211;
  if (!f->casillas[i] || (f->casilla == i && f->casillas[i] != barra)) {
   f->casillas[i] = barra;
   f->casilla = i;
   Mod::get()->setSavedValue<int>(fmt::format("cas{}", i), barra);
   aviso(fmt::format("Casilla {} guardada", i + 1));
  } else f->casilla = f->casilla == i ? -1 : i;
 }

 // Vuelve el editor a la normalidad sin salir
 void apagarTodo() {
  auto f = m_fields.self();
  cambiarModo(false, false, false);
  f->copiando = f->play = f->animar = f->fondoElegido = f->abierto = false;
  f->casilla = -1;
  f->inmortal = f->autobot = f->linkAbierto = f->editBarra = false;
  soltarSalto();
  f->dedoUI = f->dedoCopia = nullptr;
  f->toqueUI = 0;
  for (int i = 0; i < 99; i++) {
   f->opacidad[i] = 1.f;
   Mod::get()->setSavedValue<float>(clave(fmt::format("op{}", i)), 1.f);
  }
  aplicarVista();
  enderezar();
 }

 // ================= Modo y HUD =================
 // Esconde la interfaz del juego y la saca de la pantalla para que no tape toques
 void ocultarHUD() {
  auto f = m_fields.self();
  for (auto nodo : CCArrayExt<CCNode*>(this->getChildren())) {
   if (nodo == f->raiz) continue;
   bool guardado = false;
   for (auto& r : f->ocultos) if (r.data() == nodo) guardado = true;
   if (!guardado) {
    f->ocultos.push_back(nodo);
    f->posiciones.push_back(nodo->getPosition());
    f->visibles.push_back(nodo->isVisible());
    nodo->setPosition(nodo->getPosition() + CCPoint{0.f, -2000.f});
   }
   nodo->setVisible(false);
  }
 }

 void mostrarHUD() {
  auto f = m_fields.self();
  for (size_t i = 0; i < f->ocultos.size(); i++) {
   f->ocultos[i]->setPosition(f->posiciones[i]);
   f->ocultos[i]->setVisible(f->visibles[i]);
  }
  f->ocultos.clear();
  f->posiciones.clear();
  f->visibles.clear();
 }

 void enderezar() {
  auto win = CCDirector::get()->getWinSize();
  auto capa = m_editorLayer->m_objectLayer;
  CCPoint medio = {win.width / 2, win.height / 2};
  CCPoint centro = capa->convertToNodeSpace(medio);
  capa->setRotation(0.f);
  capa->setPosition(capa->getPosition() + medio - capa->convertToWorldSpace(centro));
 }

 void cambiarModo(bool dibujar, bool borrar, bool balde, bool difuminar = false) {
  auto f = m_fields.self();
  bool antes = activo();
  f->dibujar = dibujar;
  f->borrar = borrar;
  f->balde = balde;
  f->difuminar = difuminar;
  f->copiando = false;
  reiniciar();
  if (antes && !activo() && f->autoOptim) optimizarTodo();
  if (activo() && !antes) {
   this->deselectAll();
   f->capaEditor = m_editorLayer->m_currentLayer;
   f->altoBarra = m_toolbarHeight;
   m_toolbarHeight = 0.f;
   f->abierto = false; // el panel cerrado no tapa donde dibujas
   m_editorLayer->m_currentLayer = -1;
   ocultarHUD();
  } else if (!activo() && antes) {
   m_editorLayer->m_currentLayer = f->capaEditor;
   enderezar();
   mostrarHUD();
   m_toolbarHeight = f->altoBarra;
  }
 }

 void cadaCuadro(float dt) {
  if (activo()) ocultarHUD();
  auto f = m_fields.self();
  // Durante la prueba del nivel el mod no tapa la pantalla
  f->raiz->setVisible(m_editorLayer->m_playbackMode != PlaybackMode::Playing);
  if (f->toque) m_editorLayer->m_clickBetweenSteps = true;
  if (hayLink() != f->linkVisible) {
   f->linkVisible = hayLink();
   if (!f->linkVisible) f->linkAbierto = false;
   actualizar();
  }
  if (m_fields->play) m_fields->tiempo += dt;
  jugarSolo(dt);
  aplicarVista();
 }

 // ================= Capas, opacidad y animacion =================
 std::string clave(std::string const& que) {
  std::string nombre = m_editorLayer->m_level->m_levelName;
  return fmt::format("{}-{}", nombre, que);
 }

 // -1 si el objeto no es del pincel
 float opacidadTrazo(int id) {
  if (m_fields->canalesTrig.count(id)) return 1.f;
  if (id == 1011) return 1.f;
  if (id > 900 && id <= 920) return (id - 900) / 20.f;
  if (id > 940 && id <= 960) return (id - 940) / 20.f;
  return -1.f;
 }

 float verCapa(int capa) {
  auto f = m_fields.self();
  float op = f->opacidad[capa];
  if (!f->animar || capa >= f->cuadros) return op;
  if (f->play) return capa == static_cast<int>(f->tiempo * f->fps) % f->cuadros ? op : 0.f;
  if (capa == f->capa) return op;
  if (f->cebolla && capa == f->capa - 1) return op * 0.25f;
  return 0.f;
 }

 void aplicarVista() {
  auto f = m_fields.self();
  if (!f->listo) return;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   int capa = obj->m_editorLayer;
   auto base = obj->m_baseColor;
   if (!base || capa < 0 || capa > 98) continue;
   float trazo = opacidadTrazo(base->m_colorID);
   if (trazo < 0.f) continue;
   float op = trazo * verCapa(capa);
   auto alfa = static_cast<GLubyte>(255 * op);
   base->m_opacity = op;
   if (obj->m_detailColor) obj->m_detailColor->m_opacity = op;
   obj->setOpacity(alfa);
   if (obj->m_colorSprite) obj->m_colorSprite->setOpacity(alfa);
  }
  if (f->fondoElegido && m_editorLayer->m_background) {
   m_editorLayer->m_background->setColor(f->fondo);
  }
 }

 void opacidadCapa(float cambio) {
  auto f = m_fields.self();
  float v = std::clamp(f->opacidad[f->capa] + cambio, 0.f, 1.f);
  f->opacidad[f->capa] = v;
  Mod::get()->setSavedValue<float>(clave(fmt::format("op{}", f->capa)), v);
 }

 std::vector<GameObject*> deCapa(int capa) {
  std::vector<GameObject*> lista;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (obj->m_editorLayer == capa) lista.push_back(obj);
  }
  return lista;
 }

 GameObject* copiarObjeto(GameObject* obj) {
  std::string datos = obj->getSaveString(m_editorLayer);
  datos += ";";
  auto nuevos = m_editorLayer->createObjectsFromString(datos, true, true);
  if (!nuevos || nuevos->count() == 0) return nullptr;
  return static_cast<GameObject*>(nuevos->objectAtIndex(0));
 }

 // Vuelve a crear el objeto para que se respete su orden
 void reconstruir(GameObject* obj) {
  Ref<GameObject> viejo = obj;
  auto nuevo = copiarObjeto(obj);
  if (!nuevo) return;
  cambiarReferencia(obj, nuevo);
  m_editorLayer->removeObject(obj, true);
 }

 void cambiarReferencia(GameObject* viejo, GameObject* nuevo) {
  for (auto pila : {&m_fields->historial, &m_fields->futuro}) {
   for (auto& paso : *pila) {
    for (auto& r : paso.creados) if (r.data() == viejo) r = nuevo;
   }
  }
 }

 Paso& nuevoPaso() {
  auto f = m_fields.self();
  f->futuro.clear();
  if (f->historial.size() >= 60) f->historial.erase(f->historial.begin());
  f->historial.emplace_back();
  return f->historial.back();
 }

 // Quita un objeto y lo anota para poder recuperarlo
 void quitarAnotando(GameObject* obj, Paso& paso) {
  // Si se creo en este mismo paso, no hace falta recordarlo
  auto it = std::find_if(paso.creados.begin(), paso.creados.end(), [obj](Ref<GameObject> const& r) { return r.data() == obj; });
  if (it != paso.creados.end()) paso.creados.erase(it);
  else paso.quitados.push_back({std::string(obj->getSaveString(m_editorLayer)), Ref<GameObject>(obj)});
  m_editorLayer->removeObject(obj, true);
 }

 // Vuelve a preparar el canal de un objeto recreado
 void reponerCanal(GameObject* obj) {
  if (!obj->m_baseColor) return;
  int id = obj->m_baseColor->m_colorID;
  if (id > 900 && id <= 920) prepararCanal(id, {255, 255, 255}, (id - 900) / 20.f, false);
  if (id > 940 && id <= 960) prepararCanal(id, {255, 255, 255}, (id - 940) / 20.f, true);
 }

 // Deshace un paso y devuelve el paso contrario
 Paso invertir(Paso const& paso) {
  Paso contrario;
  for (auto& r : paso.creados) {
   if (!m_editorLayer->m_objects->containsObject(r.data())) continue;
   contrario.quitados.push_back({std::string(r->getSaveString(m_editorLayer)), r});
   m_editorLayer->removeObject(r.data(), true);
  }
  for (auto& q : paso.quitados) {
   auto nuevos = m_editorLayer->createObjectsFromString(q.datos + ";", true, true);
   if (!nuevos || nuevos->count() == 0) continue;
   auto obj = static_cast<GameObject*>(nuevos->objectAtIndex(0));
   reponerCanal(obj);
   cambiarReferencia(q.viejo.data(), obj);
   contrario.creados.push_back(obj);
  }
  return contrario;
 }

 void moverCapa(int paso) {
  auto f = m_fields.self();
  int a = f->capa, b = a + paso;
  if (b < 0 || b > 98) return;
  this->deselectAll();
  auto deA = deCapa(a);
  auto deB = deCapa(b);
  auto mover = [this](std::vector<GameObject*> const& lista, int destino) {
   for (auto obj : lista) {
    obj->m_editorLayer = destino;
    obj->m_zOrder = destino + 1;
    reconstruir(obj);
   }
  };
  if (paso > 0) { mover(deB, a); mover(deA, b); }
  else { mover(deA, b); mover(deB, a); }
  std::swap(f->opacidad[a], f->opacidad[b]);
  Mod::get()->setSavedValue<float>(clave(fmt::format("op{}", a)), f->opacidad[a]);
  Mod::get()->setSavedValue<float>(clave(fmt::format("op{}", b)), f->opacidad[b]);
  f->capa = b;
 }

 void duplicar() {
  auto f = m_fields.self();
  if (!f->animar || f->capa >= 98) return aviso("Primero activa Animar");
  this->deselectAll();
  auto origen = deCapa(f->capa);
  int destino = f->capa + 1;
  auto& paso = nuevoPaso();
  for (auto obj : origen) {
   auto nuevo = copiarObjeto(obj);
   if (!nuevo) continue;
   nuevo->m_editorLayer = destino;
   nuevo->m_zOrder = destino + 1;
   paso.creados.push_back(nuevo);
  }
  f->capa = destino;
  f->cuadros = std::max(f->cuadros, destino + 1);
  Mod::get()->setSavedValue<int>(clave("cuadros"), f->cuadros);
 }

 void deshacer() {
  auto f = m_fields.self();
  if (f->historial.empty()) return aviso("Nada para deshacer");
  this->deselectAll();
  auto paso = f->historial.back();
  f->historial.pop_back();
  f->futuro.push_back(invertir(paso));
 }

 void rehacer() {
  auto f = m_fields.self();
  if (f->futuro.empty()) return aviso("Nada para rehacer");
  this->deselectAll();
  auto paso = f->futuro.back();
  f->futuro.pop_back();
  f->historial.push_back(invertir(paso));
 }

 // ================= Color =================
 ccHSVValue rgbAHSV(ccColor3B c) {
  float r = c.r / 255.f, g = c.g / 255.f, b = c.b / 255.f;
  float mx = std::max({r, g, b}), mn = std::min({r, g, b});
  float d = mx - mn, h = 0.f;
  if (d > 0.f) {
   if (mx == r) h = 60.f * std::fmod((g - b) / d, 6.f);
   else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
   else h = 60.f * ((r - g) / d + 4.f);
  }
  ccHSVValue hsv;
  hsv.h = h;
  hsv.s = mx > 0.f ? d / mx : 0.f;
  hsv.v = mx;
  hsv.absoluteSaturation = true;
  hsv.absoluteBrightness = false;
  return hsv;
 }

 ccColor3B hsvARGB(float h, float s, float v) {
  h = std::fmod(h + 720.f, 360.f);
  auto canal = [&](float n) {
   float k = std::fmod(n + h / 60.f, 6.f);
   float val = v - v * s * std::max(0.f, std::min({k, 4.f - k, 1.f}));
   return static_cast<GLubyte>(std::round(val * 255.f));
  };
  return {canal(5.f), canal(3.f), canal(1.f)};
 }

 ccColor3B colorDe(GameObject* obj) {
  auto parte = obj->m_baseColor;
  if (!parte) return obj->getColor();
  int id = parte->m_colorID != 0 ? parte->m_colorID : parte->m_defaultColorID;
  ccColor3B base = obj->getColor();
  if (m_fields->canalesTrig.count(id)) {
   if (auto c = m_editorLayer->m_effectManager->getColorAction(id)) base = c->m_color;
  }
  else if (opacidadTrazo(id) >= 0.f) base = {255, 255, 255};
  else if (id == 1010) base = {0, 0, 0};
  else if (auto c = m_editorLayer->m_effectManager->getColorAction(id)) base = c->m_color;
  if (!parte->m_usesHSV && parte->m_hsv.h == 0.f) return base;
  auto v = rgbAHSV(base);
  auto a = parte->m_hsv;
  float s = a.absoluteSaturation ? v.s + a.s : v.s * a.s;
  float br = a.absoluteBrightness ? v.v + a.v : v.v * a.v;
  return hsvARGB(v.h + a.h, std::clamp(s, 0.f, 1.f), std::clamp(br, 0.f, 1.f));
 }

 void copiarColor(CCPoint pos) {
  GameObject* cercano = nullptr;
  float mejor = 30.f;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   float d = ccpDistance(obj->getPosition(), pos);
   if (d <= mejor) { mejor = d; cercano = obj; }
  }
  if (!cercano) return aviso("No hay ningun objeto ahi");
  m_fields->color = colorDe(cercano);
  m_fields->copiando = false;
  actualizar();
 }

 void prepararCanal(int id, ccColor3B color, float opacidad, bool glow) {
  auto manager = m_editorLayer->m_effectManager;
  auto c = manager->getColorAction(id);
  if (!c) return;
  c->m_color = c->m_fromColor = c->m_toColor = color;
  c->m_fromOpacity = c->m_toOpacity = c->m_currentOpacity = opacidad;
  c->m_blending = glow;
  c->m_duration = 0.f;
  c->m_colorID = id;
  manager->setColorAction(c, id);
  manager->colorActionChanged(c);
  m_editorLayer->m_updateColorSprites = true;
 }

 // ================= Crear y borrar =================
 float azar() {
  return std::uniform_real_distribution<float>(-1.f, 1.f)(m_fields->azar);
 }

 // Cada nivel de opacidad usa su propio canal blanco
 GameObject* sello(CCPoint pos, float ex, float ey, float opacidad, float giro, ccHSVValue hsv) {
  auto f = m_fields.self();
  int tipo = objetoPincel();
  auto obj = m_editorLayer->createObject(tipo, pos, true);
  if (!obj) return nullptr;
  obj->updateCustomScaleX(ex);
  obj->updateCustomScaleY(ey);
  obj->setScaleX(ex);
  obj->setScaleY(ey);
  obj->m_scaleX = ex;
  obj->m_scaleY = ey;
  if (giro != 0.f) obj->setRotation(giro);
  obj->m_editorLayer = f->capa;
  obj->m_zOrder = f->capa + 1;

  int nivel = std::clamp(static_cast<int>(std::round(opacidad * 20)), 1, 20);
  bool glow = f->tipo == 2;
  int id = glow ? 940 + nivel : (nivel == 20 ? 1011 : 900 + nivel);
  if (id != 1011) prepararCanal(id, {255, 255, 255}, nivel / 20.f, glow);
  for (auto parte : {obj->m_baseColor, obj->m_detailColor}) {
   if (!parte) continue;
   parte->m_colorID = id;
   parte->m_hsv = hsv;
   parte->m_usesHSV = true;
  }
  if (!f->historial.empty()) f->historial.back().creados.push_back(obj);
  return obj;
 }

 ccColor3B hsvARGB(ccHSVValue c) { return hsvARGB(c.h, c.s, c.v); }

 ccHSVValue colorVariado() {
  auto f = m_fields.self();
  auto hsv = rgbAHSV(f->color);
  hsv.h += azar() * 180.f * f->matiz / 100.f;
  hsv.s = std::clamp(hsv.s + azar() * f->satur / 100.f, 0.f, 1.f);
  hsv.v = std::clamp(hsv.v + azar() * 0.6f * f->brillo / 100.f, 0.05f, 1.f);
  hsv.v *= f->sombra;
  while (hsv.h > 180.f) hsv.h -= 360.f;
  while (hsv.h < -180.f) hsv.h += 360.f;
  return hsv;
 }

 void punto(CCPoint pos, float e) {
  auto f = m_fields.self();
  if (f->varTam > 0) e *= std::pow(3.f, azar() * f->varTam / 100.f);
  float giro = f->varRot > 0 ? azar() * 180.f * f->varRot / 100.f : 0.f;
  auto hsv = colorVariado();
  if (f->tipo > 0) {
   sello(pos, e * 2.6f, e * 2.6f, f->opPincel * 0.1f, giro, hsv);
   sello(pos, e * 1.7f, e * 1.7f, f->opPincel * 0.2f, giro, hsv);
   sello(pos, e, e, f->opPincel * 0.7f, giro, hsv);
  } else {
   sello(pos, e, e, f->opPincel, giro, hsv);
  }
 }

 void borrarEn(CCPoint pos) {
  auto f = m_fields.self();
  float radio = std::max(8.f, f->tam * 30.f);
  std::vector<GameObject*> lista;
  for (auto obj : deCapa(f->capa)) {
   if (ccpDistance(obj->getPosition(), pos) <= radio) lista.push_back(obj);
  }
  if (f->historial.empty()) return;
  if (!lista.empty()) f->futuro.clear();
  for (auto obj : lista) quitarAnotando(obj, f->historial.back());
 }

 // Si hay dibujos en capas de arriba, se recrean para que queden encima
 void ordenarTrazo() {
  auto f = m_fields.self();
  std::vector<GameObject*> arriba;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   auto base = obj->m_baseColor;
   if (obj->m_editorLayer > f->capa && base && opacidadTrazo(base->m_colorID) >= 0.f) arriba.push_back(obj);
  }
  if (arriba.size() > 1500) return;
  std::stable_sort(arriba.begin(), arriba.end(), [](GameObject* a, GameObject* b) {
   return a->m_editorLayer < b->m_editorLayer;
  });
  for (auto obj : arriba) reconstruir(obj);
 }

 // ================= Relleno con objetos estirados =================
 // Con un diamante, Solape 2 cubre cada franja sin huecos
 void crearFranjas(std::vector<Franja> const& lista) {
  auto f = m_fields.self();
  int n = 0;
  for (auto& r : lista) {
   if (++n > static_cast<int>(f->maxObj)) break;
   float ex = (r.x1 - r.x0) / 30.f * f->solape;
   float ey = (r.y1 - r.y0) / 30.f * f->solape;
   sello({(r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2}, ex, ey, f->opPincel, 0.f, colorVariado());
  }
 }

 void rellenarPoligono(std::vector<CCPoint> const& t) {
  auto f = m_fields.self();
  float alto = std::clamp(30.f * f->tam, 3.f, 30.f);
  float ymin = t.front().y, ymax = ymin;
  for (auto& p : t) { ymin = std::min(ymin, p.y); ymax = std::max(ymax, p.y); }
  if ((ymax - ymin) / alto > 500) return aviso("Area muy grande: agranda el pincel");
  std::vector<Franja> lista;
  for (float y = ymin; y < ymax; y += alto) {
   float medio = y + alto / 2;
   std::vector<float> cortes;
   for (size_t i = 0; i < t.size(); i++) {
    CCPoint a = t[i], b = t[(i + 1) % t.size()];
    if ((a.y > medio) != (b.y > medio)) cortes.push_back(a.x + (medio - a.y) * (b.x - a.x) / (b.y - a.y));
   }
   std::sort(cortes.begin(), cortes.end());
   for (size_t i = 0; i + 1 < cortes.size(); i += 2) {
    agregarFranja(lista, {cortes[i], cortes[i + 1], y, y + alto});
   }
  }
  crearFranjas(lista);
 }

 void rellenar(CCPoint toque) {
  auto f = m_fields.self();
  auto win = CCDirector::get()->getWinSize();
  CCPoint a = enElNivel({0, 0});
  CCPoint b = a;
  for (CCPoint e : {CCPoint{win.width, 0}, CCPoint{0, win.height}, CCPoint{win.width, win.height}}) {
   CCPoint p = enElNivel(e);
   a = CCPoint(std::min(a.x, p.x), std::min(a.y, p.y));
   b = CCPoint(std::max(b.x, p.x), std::max(b.y, p.y));
  }
  float celda = std::clamp(30.f * f->tam, 5.f, 30.f);
  int cols = static_cast<int>((b.x - a.x) / celda) + 1;
  int filas = static_cast<int>((b.y - a.y) / celda) + 1;
  if (cols * filas > 30000) return aviso("Acercate o agranda el pincel");

  std::vector<char> lleno(cols * filas, 0);
  for (auto obj : deCapa(f->capa)) {
   CCPoint p = obj->getPosition();
   float giro = obj->getRotation() * 0.0174533f;
   float mx = 15.f * std::abs(obj->getScaleX()) + celda * 0.35f;
   float my = 15.f * std::abs(obj->getScaleY()) + celda * 0.35f;
   float r = std::max(mx, my);
   int x0 = std::max(0, static_cast<int>((p.x - r - a.x) / celda));
   int x1 = std::min(cols - 1, static_cast<int>((p.x + r - a.x) / celda));
   int y0 = std::max(0, static_cast<int>((p.y - r - a.y) / celda));
   int y1 = std::min(filas - 1, static_cast<int>((p.y + r - a.y) / celda));
   for (int y = y0; y <= y1; y++) {
    for (int x = x0; x <= x1; x++) {
     float dx = a.x + (x + 0.5f) * celda - p.x;
     float dy = a.y + (y + 0.5f) * celda - p.y;
     // Se mide en la orientacion del objeto, que puede estar estirado
     float u = dx * std::cos(giro) - dy * std::sin(giro);
     float v = dx * std::sin(giro) + dy * std::cos(giro);
     if (std::abs(u) <= mx && std::abs(v) <= my) lleno[y * cols + x] = 1;
    }
   }
  }

  int sx = static_cast<int>((toque.x - a.x) / celda);
  int sy = static_cast<int>((toque.y - a.y) / celda);
  if (sx < 0 || sy < 0 || sx >= cols || sy >= filas || lleno[sy * cols + sx]) return aviso("Toca un espacio vacio");
  std::vector<int> pila = {sy * cols + sx};
  std::vector<int> zona;
  lleno[pila[0]] = 1;
  while (!pila.empty()) {
   int i = pila.back();
   pila.pop_back();
   zona.push_back(i);
   int x = i % cols, y = i / cols;
   if (x == 0 || y == 0 || x == cols - 1 || y == filas - 1) return aviso("La zona no esta cerrada");
   for (int v : {i - 1, i + 1, i - cols, i + cols}) {
    if (!lleno[v]) { lleno[v] = 1; pila.push_back(v); }
   }
   if (zona.size() > 6000) return aviso("Zona muy grande: agranda el pincel");
  }
  // Junta las celdas vecinas en rectangulos
  std::sort(zona.begin(), zona.end());
  std::vector<Franja> lista;
  for (size_t i = 0; i < zona.size();) {
   size_t j = i;
   while (j + 1 < zona.size() && zona[j + 1] == zona[j] + 1) j++;
   int x = zona[i] % cols, y = zona[i] / cols;
   float px = a.x + x * celda, py = a.y + y * celda;
   agregarFranja(lista, {px, px + (j - i + 1) * celda, py, py + celda});
   i = j + 1;
  }
  nuevoPaso();
  crearFranjas(lista);
  ordenarTrazo();
  if (f->unirAuto) unirUltimo();
 }

 // ================= Trazo y formas =================
 float medir(std::vector<CCPoint> const& t) {
  float total = 0.f;
  for (size_t i = 1; i < t.size(); i++) total += ccpDistance(t[i - 1], t[i]);
  return total;
 }

 std::vector<CCPoint> repartir(std::vector<CCPoint> const& t, int n) {
  std::vector<float> largo = {0.f};
  for (size_t i = 1; i < t.size(); i++) largo.push_back(largo.back() + ccpDistance(t[i - 1], t[i]));
  if (n < 2 || largo.back() <= 0.f) return {t.front()};
  std::vector<CCPoint> res;
  size_t j = 1;
  for (int i = 0; i < n; i++) {
   float d = largo.back() * i / (n - 1);
   while (j < t.size() - 1 && largo[j] < d) j++;
   float tramo = largo[j] - largo[j - 1];
   float k = tramo > 0.f ? std::clamp((d - largo[j - 1]) / tramo, 0.f, 1.f) : 0.f;
   res.push_back(t[j - 1] + (t[j] - t[j - 1]) * k);
  }
  return res;
 }

 // Deja solo los puntos donde el trazo cambia de direccion
 std::vector<CCPoint> simplificar(std::vector<CCPoint> const& t, float tol) {
  if (t.size() < 3) return t;
  CCPoint a = t.front(), b = t.back();
  float largo = ccpDistance(a, b), peor = 0.f;
  size_t corte = 0;
  for (size_t i = 1; i + 1 < t.size(); i++) {
   float d = largo > 0.01f
    ? std::abs((b.x - a.x) * (a.y - t[i].y) - (a.x - t[i].x) * (b.y - a.y)) / largo
    : ccpDistance(a, t[i]);
   if (d > peor) { peor = d; corte = i; }
  }
  if (peor <= tol) return {a, b};
  auto uno = simplificar({t.begin(), t.begin() + corte + 1}, tol);
  auto dos = simplificar({t.begin() + corte, t.end()}, tol);
  uno.insert(uno.end(), dos.begin() + 1, dos.end());
  return uno;
 }

 // Las formas se calculan en pantalla para que sigan la vista rotada
 std::vector<CCPoint> figura(CCPoint a, CCPoint b) {
  std::vector<CCPoint> p;
  int forma = m_fields->forma;
  if (forma == 1) p = {a, b};
  else if (forma == 2 || forma >= 6) p = {a, {b.x, a.y}, b, {a.x, b.y}, a};
  else if (forma == 5) p = {{a.x, a.y}, {(a.x + b.x) / 2, b.y}, {b.x, a.y}, {a.x, a.y}};
  else {
   CCPoint c = forma == 3 ? a : (a + b) * 0.5f;
   float rx = forma == 3 ? ccpDistance(a, b) : std::abs(b.x - a.x) / 2;
   float ry = forma == 3 ? rx : std::abs(b.y - a.y) / 2;
   for (int i = 0; i <= 64; i++) {
    float g = i * 6.2831853f / 64.f;
    p.push_back({c.x + std::cos(g) * rx, c.y + std::sin(g) * ry});
   }
  }
  for (auto& q : p) q = enElNivel(q);
  return p;
 }

 void predecir() {
  auto f = m_fields.self();
  if (f->predic == 0 || f->trazo.size() < 3) return;
  float total = medir(f->trazo);
  auto p = repartir(f->trazo, 64);
  if (p.size() < 64) return;
  auto ideal = p;
  CCPoint a = p.front(), b = p.back();
  if (ccpDistance(a, b) > total * 0.88f) {
   for (int i = 0; i < 64; i++) ideal[i] = a + (b - a) * (i / 63.f);
  } else if (ccpDistance(a, b) < total * 0.25f && total > 40.f) {
   CCPoint centro = {0, 0};
   for (auto& q : p) centro = centro + q;
   centro = centro * (1.f / 64.f);
   float radio = 0.f;
   for (auto& q : p) radio += ccpDistance(centro, q);
   radio /= 64.f;
   for (int i = 0; i < 64; i++) {
    float d = ccpDistance(centro, p[i]);
    if (d > 0.f) ideal[i] = centro + (p[i] - centro) * (radio / d);
   }
   ideal[63] = ideal[0];
  } else {
   for (int vuelta = 0; vuelta < 25; vuelta++) {
    for (int i = 1; i < 63; i++) ideal[i] = (ideal[i - 1] + ideal[i] * 2.f + ideal[i + 1]) * 0.25f;
   }
  }
  float k = f->predic / 100.f;
  for (int i = 0; i < 64; i++) p[i] = p[i] + (ideal[i] - p[i]) * k;
  f->trazo = p;
 }

 bool cerrado(std::vector<CCPoint> const& t) {
  return t.size() > 2 && ccpDistance(t.front(), t.back()) < medir(t) * 0.2f;
 }

 void terminarTrazo() {
  auto f = m_fields.self();
  if (f->trazo.empty()) return;
  if (f->forma >= 6) return modelo3D();
  if (f->cristal) {
   if (f->trazo.size() < 3) return;
   nuevoPaso();
   return crearCristal(f->trazo);
  }
  if (f->forma == 0 && !f->toque) predecir();
  nuevoPaso();
  if (f->relleno && f->relTri && cerrado(f->trazo)) rellenarTriangulos(f->trazo);
  if (f->uno && f->forma > 0) {
   formaUnica();
  } else {
   if (f->relleno && !f->relTri && cerrado(f->trazo)) rellenarPoligono(f->trazo);
   // Optimizado: un objeto estirado por cada tramo recto (con bloques cuadrados)
   if (f->optimizar && f->tipo == 0 && f->objetos < 1 && !f->acento && medir(f->trazo) > 1.f) {
    auto p = simplificar(f->trazo, f->tol);
    for (size_t i = 1; i < p.size(); i++) {
     CCPoint d = p[i] - p[i - 1];
     float ex = (ccpDistance(p[i - 1], p[i]) + 30.f * f->tam) / 30.f;
     float giro = -std::atan2(d.y, d.x) * 57.29578f;
     sello((p[i - 1] + p[i]) * 0.5f, ex, f->tam, f->opPincel, giro, colorVariado());
    }
   } else {
    for (auto& m : muestras(f->trazo)) punto(m.pos, m.escala);
   }
  }
  ordenarTrazo();
  if (f->unirAuto) unirUltimo();
  sonar(3, 1.2f);
 }

 void redibujarVista() {
  auto f = m_fields.self();
  f->vista->clear();
  auto color = ccc4FFromccc3B(f->color);
  color.a = f->opPincel * f->opacidad[f->capa];
  for (size_t i = 1; i < f->trazo.size(); i++) {
   float k = i / float(f->trazo.size());
   float radio = f->difuminar ? radioDifuminar() : 15.f * (f->forma == 0 ? perfil(k) : f->tam);
   f->vista->drawSegment(f->trazo[i - 1], f->trazo[i], radio, f->difuminar ? ccColor4F{1.f, 1.f, 1.f, 0.25f} : color);
  }
 }

 // ================= Formas de un solo objeto =================
 // Estira un objeto (el elegido en el editor) hasta un ancho y alto dados
 GameObject* pieza(CCPoint pos, float ancho, float alto, float giro, ccHSVValue hsv) {
  auto obj = sello(pos, 1.f, 1.f, m_fields->opPincel, giro, hsv);
  if (!obj) return nullptr;
  CCSize t = obj->getContentSize();
  float ex = ancho / (t.width > 1 ? t.width : 30.f);
  float ey = alto / (t.height > 1 ? t.height : 30.f);
  estirar(obj, ex, ey);
  return obj;
 }

 void estirar(GameObject* obj, float ex, float ey) {
  obj->updateCustomScaleX(ex);
  obj->updateCustomScaleY(ey);
  obj->setScaleX(ex);
  obj->setScaleY(ey);
  obj->m_scaleX = ex;
  obj->m_scaleY = ey;
 }

 void formaUnica() {
  auto f = m_fields.self();
  CCPoint a = f->inicio, b = f->fin2;
  float giro = -m_editorLayer->m_objectLayer->getRotation();
  CCPoint o = enElNivel(a);
  if (f->forma == 1) {
   CCPoint d = enElNivel(b) - o;
   pieza((o + enElNivel(b)) * 0.5f, ccpDistance(o, enElNivel(b)), 30.f * f->tam,
    -std::atan2(d.y, d.x) * 57.29578f, colorVariado());
  } else if (f->forma == 3) {
   float d = ccpDistance(o, enElNivel(b)) * 2;
   pieza(o, d, d, giro, colorVariado());
  } else {
   float ancho = ccpDistance(o, enElNivel(CCPoint{b.x, a.y}));
   float alto = ccpDistance(o, enElNivel(CCPoint{a.x, b.y}));
   if (f->forma == 5 && b.y < a.y) giro += 180.f;
   pieza(enElNivel((a + b) * 0.5f), ancho, alto, giro, colorVariado());
  }
 }

 // ================= 3D con degradados =================
 // Esfera: usa un objeto circulo. Cubo, cilindro y degradado: un bloque cuadrado
 void modelo3D() {
  auto f = m_fields.self();
  CCPoint a = f->inicio, b = f->fin2;
  CCPoint medio = (a + b) * 0.5f;
  float w = std::abs(b.x - a.x), h = std::abs(b.y - a.y);
  if (w < 8 || h < 8) return aviso("Arrastra para dar el tamano");
  float zoom = m_editorLayer->m_objectLayer->getScale();
  float giro = -m_editorLayer->m_objectLayer->getRotation();
  float luz = f->luz * 0.0174533f;
  int n = static_cast<int>(f->pasos);
  nuevoPaso();
  if (f->modo3d == 0) {
   gradiente3D(a, b);
   if (f->unirAuto) unirUltimo();
   sonar(7);
   return;
  }
  if (f->forma == 6) {
   float R = std::min(w, h) / 2;
   for (int i = 0; i < n; i++) {
    float t = i / float(n - 1);
    float r = R * (1.f - 0.85f * t);
    CCPoint c = medio + CCPoint{std::cos(luz), std::sin(luz)} * (R * 0.55f * t);
    f->sombra = 0.25f + 0.75f * t;
    pieza(enElNivel(c), 2 * r / zoom, 2 * r / zoom, giro, colorVariado());
   }
  } else if (f->forma == 8) {
   for (int i = 0; i < n; i++) {
    float u = (i + 0.5f) / n * 2 - 1;
    float nz = std::sqrt(1 - u * u);
    f->sombra = 0.25f + 0.75f * std::max(0.f, u * std::cos(luz) + nz * 0.7f);
    f->sombra = std::min(f->sombra, 1.f);
    pieza(enElNivel(medio + CCPoint{u * w / 2, 0.f}), w / n * 1.05f / zoom, h / zoom, giro, colorVariado());
   }
  } else if (f->forma == 9) {
   ccColor3B c1 = f->color, c2 = f->color2;
   bool porX = std::abs(std::cos(luz)) > 0.7f;
   for (int i = 0; i < n; i++) {
    float t = i / float(n - 1);
    auto mezcla = [t](int x, int y) { return static_cast<GLubyte>(x + (y - x) * t); };
    f->color = {mezcla(c1.r, c2.r), mezcla(c1.g, c2.g), mezcla(c1.b, c2.b)};
    float u = (i + 0.5f) / n - 0.5f;
    CCPoint c = medio + (porX ? CCPoint{u * w, 0.f} : CCPoint{0.f, u * h});
    pieza(enElNivel(c), (porX ? w / n * 1.05f : w) / zoom, (porX ? h : h / n * 1.05f) / zoom, giro, colorVariado());
   }
   f->color = c1;
  } else {
   float s = std::min(w, h) / 3.2f;
   float ry = f->giro3d * 0.0174533f, rx = f->incl * 0.0174533f;
   auto girar = [&](float x, float y, float z, float* out) {
    float x2 = x * std::cos(ry) + z * std::sin(ry);
    float z2 = -x * std::sin(ry) + z * std::cos(ry);
    out[0] = x2;
    out[1] = y * std::cos(rx) - z2 * std::sin(rx);
    out[2] = y * std::sin(rx) + z2 * std::cos(rx);
   };
   for (int eje = 0; eje < 3; eje++) {
    for (float lado : {-1.f, 1.f}) {
     float n3[3] = {0, 0, 0}, nr[3];
     n3[eje] = lado;
     girar(n3[0], n3[1], n3[2], nr);
     if (nr[2] <= 0.02f) continue;
     std::vector<CCPoint> cara;
     static const float esq[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
     for (auto& q : esq) {
      float v[3], vr[3];
      v[eje] = lado;
      v[(eje + 1) % 3] = q[0];
      v[(eje + 2) % 3] = q[1];
      girar(v[0], v[1], v[2], vr);
      cara.push_back(enElNivel(medio + CCPoint{vr[0] * s, vr[1] * s}));
     }
     float d = (nr[0] * std::cos(luz) + nr[1] * std::sin(luz) + nr[2]) / 1.41f;
     f->sombra = std::clamp(0.2f + 0.8f * d, 0.2f, 1.f);
     rellenarPoligono(cara);
    }
   }
  }
  f->sombra = 1.f;
  ordenarTrazo();
  if (f->unirAuto) unirUltimo();
  sonar(7);
 }

 // ---------- 3D con triggers de gradiente ----------
 ccColor3B sombrear(ccColor3B c, float k) {
  auto canal = [k](int x) { return static_cast<GLubyte>(std::clamp(x * k, 0.f, 255.f)); };
  return {canal(c.r), canal(c.g), canal(c.b)};
 }

 int canalNuevo(ccColor3B c) {
  int id = Mod::get()->getSavedValue<int>(clave("canal"), 600);
  if (id > 890 || id < 100) id = 100;
  if (id >= 500 && id <= 507) id = 508;
  Mod::get()->setSavedValue<int>(clave("canal"), id + 1);
  prepararCanal(id, c, 1.f, false);
  return id;
 }

 void crearTexto(std::string const& texto) {
  auto nuevos = m_editorLayer->createObjectsFromString(texto, true, true);
  if (!nuevos) return;
  for (auto obj : CCArrayExt<GameObject*>(nuevos)) m_fields->historial.back().creados.push_back(obj);
 }

 // Un punto invisible con su propio grupo: sirve de esquina del gradiente
 int vertice(CCPoint p, std::unordered_set<int>& usados) {
  int g = m_editorLayer->getNextFreeGroupID(usados);
  usados.insert(g);
  crearTexto(fmt::format("1,211,2,{:.2f},3,{:.2f},20,{},57,{},64,1,135,1,128,0.2,129,0.2;", p.x, p.y, m_fields->capa, g));
  return g;
 }

 // v1-v2 llevan el color c1 y v3-v4 el color c2
 void triggerGradiente(int c1, int c2, int v1, int v2, int v3, int v4, int numero) {
  auto f = m_fields.self();
  std::pair<int, int> par = {c1, c2};
  if (std::find(f->grads.begin(), f->grads.end(), par) == f->grads.end()) {
   f->grads.push_back(par);
   f->gradSel = static_cast<int>(f->grads.size()) - 1;
   std::string guardar;
   for (auto& g : f->grads) guardar += fmt::format("{} {} ", g.first, g.second);
   Mod::get()->setSavedValue<std::string>(clave("grads"), guardar);
  }
  crearTexto(fmt::format("1,2903,2,{},3,{},20,{},21,{},22,{},202,{},203,{},204,{},205,{},206,{},207,1,209,{},456,1;",
   3 + numero % 25, 315 + (numero / 40) * 30, f->capa, c1, c2, static_cast<int>(f->capaGrad), v1, v2, v3, v4, numero));
 }

 void gradiente3D(CCPoint a, CCPoint b) {
  auto f = m_fields.self();
  CCPoint medio = (a + b) * 0.5f;
  float w = std::abs(b.x - a.x), h = std::abs(b.y - a.y);
  float luz = f->luz * 0.0174533f;
  int numero = Mod::get()->getSavedValue<int>(clave("grad"), 1);
  std::unordered_set<int> usados;
  auto esquina = [&](CCPoint p) { return vertice(enElNivel(p), usados); };
  auto en = [&](float x, float y) { return CCPoint{medio.x + x, medio.y + y}; };

  if (f->forma == 6) { // Esfera: abanico de gradientes desde el brillo hasta el borde
   float R = std::min(w, h) / 2;
   int lados = std::clamp(static_cast<int>(f->pasos), 8, 24);
   int claro = canalNuevo(sombrear(f->color, 1.25f)), oscuro = canalNuevo(sombrear(f->color, 0.2f));
   int centro = esquina(en(std::cos(luz) * R * 0.45f, std::sin(luz) * R * 0.45f));
   std::vector<int> borde;
   for (int i = 0; i < lados; i++) {
    float g = i * 6.2831853f / lados;
    borde.push_back(esquina(en(std::cos(g) * R, std::sin(g) * R)));
   }
   for (int i = 0; i < lados; i++) {
    triggerGradiente(claro, oscuro, centro, centro, borde[i], borde[(i + 1) % lados], numero++);
   }
  } else if (f->forma == 8) { // Cilindro: dos mitades
   float x = std::clamp(std::cos(luz), -0.7f, 0.7f) * w / 2;
   int claro = canalNuevo(sombrear(f->color, 1.15f)), oscuro = canalNuevo(sombrear(f->color, 0.25f));
   int ab = esquina(en(x, -h / 2)), ar = esquina(en(x, h / 2));
   int iab = esquina(en(-w / 2, -h / 2)), iar = esquina(en(-w / 2, h / 2));
   int dab = esquina(en(w / 2, -h / 2)), dar = esquina(en(w / 2, h / 2));
   triggerGradiente(oscuro, claro, iab, iar, ab, ar, numero++);
   triggerGradiente(claro, oscuro, ab, ar, dab, dar, numero++);
  } else if (f->forma == 9) { // Degradado de Color 1 a Color 2 segun la luz
   int uno = canalNuevo(f->color), dos = canalNuevo(f->color2);
   int bl = esquina(en(-w / 2, -h / 2)), br = esquina(en(w / 2, -h / 2));
   int tl = esquina(en(-w / 2, h / 2)), tr = esquina(en(w / 2, h / 2));
   int cuadrante = static_cast<int>(std::round(f->luz / 90.f)) % 4;
   if (cuadrante == 0) triggerGradiente(uno, dos, bl, tl, br, tr, numero++);
   else if (cuadrante == 1) triggerGradiente(uno, dos, bl, br, tl, tr, numero++);
   else if (cuadrante == 2) triggerGradiente(uno, dos, br, tr, bl, tl, numero++);
   else triggerGradiente(uno, dos, tl, tr, bl, br, numero++);
  } else { // Cubo: un gradiente por cara visible
   float s = std::min(w, h) / 3.2f;
   float ry = f->giro3d * 0.0174533f, rx = f->incl * 0.0174533f;
   auto girar = [&](float x, float y, float z, float* out) {
    float x2 = x * std::cos(ry) + z * std::sin(ry);
    float z2 = -x * std::sin(ry) + z * std::cos(ry);
    out[0] = x2;
    out[1] = y * std::cos(rx) - z2 * std::sin(rx);
    out[2] = y * std::sin(rx) + z2 * std::cos(rx);
   };
   static const float esq[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
   for (int eje = 0; eje < 3; eje++) {
    for (float lado : {-1.f, 1.f}) {
     float n3[3] = {0, 0, 0}, nr[3];
     n3[eje] = lado;
     girar(n3[0], n3[1], n3[2], nr);
     if (nr[2] <= 0.02f) continue;
     float d = std::clamp(0.25f + 0.75f * (nr[0] * std::cos(luz) + nr[1] * std::sin(luz) + nr[2]) / 1.41f, 0.25f, 1.1f);
     int claro = canalNuevo(sombrear(f->color, d * 1.15f)), oscuro = canalNuevo(sombrear(f->color, d * 0.65f));
     int g[4];
     for (int i = 0; i < 4; i++) {
      float v[3], vr[3];
      v[eje] = lado;
      v[(eje + 1) % 3] = esq[i][0];
      v[(eje + 2) % 3] = esq[i][1];
      girar(v[0], v[1], v[2], vr);
      g[i] = esquina(en(vr[0] * s, vr[1] * s));
     }
     triggerGradiente(oscuro, claro, g[0], g[1], g[2], g[3], numero++);
    }
   }
  }
  Mod::get()->setSavedValue<int>(clave("grad"), numero);
  m_editorLayer->updateGradientLayers();
 }

 // ================= Relleno con triangulos =================
 // Cada triangulo es un gradiente con dos esquinas en el mismo punto
 void rellenarTriangulos(std::vector<CCPoint> const& t) {
  float tol = 2.f;
  auto p = simplificar(t, tol);
  while (p.size() > 60) p = simplificar(t, tol += 1.f);
  if (p.size() > 3 && ccpDistance(p.front(), p.back()) < 6.f) p.pop_back();
  if (p.size() < 3) return;
  auto cruz = [](CCPoint a, CCPoint b, CCPoint c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
  float area = 0.f;
  for (size_t i = 0; i < p.size(); i++) area += p[i].x * p[(i + 1) % p.size()].y - p[(i + 1) % p.size()].x * p[i].y;
  if (area < 0.f) std::reverse(p.begin(), p.end());
  int numero = Mod::get()->getSavedValue<int>(clave("grad"), 1);
  int canal = canalNuevo(m_fields->color);
  std::unordered_set<int> usados;
  std::vector<int> g;
  for (auto& q : p) g.push_back(vertice(q, usados));
  std::vector<size_t> ids;
  for (size_t i = 0; i < p.size(); i++) ids.push_back(i);
  while (ids.size() >= 3) {
   bool corto = false;
   for (size_t i = 0; i < ids.size() && !corto; i++) {
    size_t a = ids[(i + ids.size() - 1) % ids.size()], b = ids[i], c = ids[(i + 1) % ids.size()];
    if (cruz(p[a], p[b], p[c]) <= 0.f) continue;
    bool libre = true;
    for (size_t j : ids) {
     if (j == a || j == b || j == c) continue;
     if (cruz(p[a], p[b], p[j]) >= 0.f && cruz(p[b], p[c], p[j]) >= 0.f && cruz(p[c], p[a], p[j]) >= 0.f) { libre = false; break; }
    }
    if (!libre) continue;
    triggerGradiente(canal, canal, g[a], g[a], g[b], g[c], numero++);
    ids.erase(ids.begin() + i);
    corto = true;
   }
   if (!corto) break; // la linea se cruza consigo misma
  }
  Mod::get()->setSavedValue<int>(clave("grad"), numero);
  m_editorLayer->updateGradientLayers();
 }

 // Permite editar degradados ya hechos: se selecciona su trigger
 void registrarSeleccion() {
  auto f = m_fields.self();
  auto sel = this->getSelectedObjects();
  if (!sel) return;
  for (auto obj : CCArrayExt<GameObject*>(sel)) {
   if (obj->m_objectID != 2903) continue;
   std::stringstream ss(std::string(obj->getSaveString(m_editorLayer)));
   std::string k, v;
   int a = 0, b = 0;
   while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) {
    if (k == "21") a = static_cast<int>(std::strtol(v.c_str(), nullptr, 10));
    if (k == "22") b = static_cast<int>(std::strtol(v.c_str(), nullptr, 10));
   }
   if (!a) continue;
   std::pair<int, int> par = {a, b ? b : a};
   auto it = std::find(f->grads.begin(), f->grads.end(), par);
   if (it == f->grads.end()) it = f->grads.insert(f->grads.end(), par);
   f->gradSel = static_cast<int>(it - f->grads.begin());
   return;
  }
 }

 // ================= Paralax =================
 // Agrupa la seleccion (o la capa) y crea un Move trigger atado a la camara en X
 void crearParalax() {
  int grupo = agrupar();
  if (!grupo) return;
  // Fuerza: cuanto acompana a la camara (mas alto = se ve mas lejos)
  crearTexto(fmt::format("1,901,2,15,3,{},10,999,51,{},141,1,143,{:.2f};", 465 + m_fields->capa * 30, grupo, m_fields->fuerza / 100.f));
 }

 void triggerDe(int i) {
  auto& t = TRIGGERS[i];
  int g = 0;
  if (t.grupo) {
   g = agrupar();
   if (!g) return;
  } else nuevoPaso();
  auto win = CCDirector::get()->getWinSize();
  CCPoint p = enElNivel(CCPoint{win.width / 2, win.height / 2});
  std::string s = fmt::format("1,{},2,{},3,{}", t.id, p.x, p.y);
  if (g) s += fmt::format(",51,{}", g);
  if (t.extra[0]) s += fmt::format(",{}", t.extra);
  if (t.id == 1006) {
   auto c = m_fields->color;
   s += fmt::format(",7,{},8,{},9,{}", int(c.r), int(c.g), int(c.b));
  }
  if (t.id == 1346) s += fmt::format(",71,{}", g);
  crearTexto(s + ";");
  if (g) aviso(fmt::format("Trigger {} para el grupo {}", t.nombre, g));
  else aviso(fmt::format("Trigger {} puesto", t.nombre));
 }

 int agrupar() {
  auto f = m_fields.self();
  std::vector<GameObject*> lista;
  if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  if (lista.empty()) lista = deCapa(f->capa);
  lista.erase(std::remove_if(lista.begin(), lista.end(), [](GameObject* o) {
   if (o->m_objectID == 899 || o->m_objectID == 2903) return true;
   for (auto& t : TRIGGERS) if (t.id == o->m_objectID) return true;
   return false;
  }), lista.end());
  if (!revisarCantidad(lista)) return 0;
  this->deselectAll();
  std::unordered_set<int> usados;
  int grupo = m_editorLayer->getNextFreeGroupID(usados);
  auto& paso = nuevoPaso();
  int hechos = 0;
  for (auto obj : lista) {
   std::string antes = obj->getSaveString(m_editorLayer);
   std::stringstream ss(antes);
   std::string k, v, res;
   bool tenia = false;
   while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) {
    if (k == "57") { v += fmt::format(".{}", grupo); tenia = true; }
    if (!res.empty()) res += ",";
    res += k + "," + v;
   }
   if (!tenia) res += fmt::format(",57,{}", grupo);
   auto nuevos = m_editorLayer->createObjectsFromString(res + ";", true, true);
   if (!nuevos || nuevos->count() == 0) continue;
   auto nuevo = static_cast<GameObject*>(nuevos->objectAtIndex(0));
   reponerCanal(nuevo);
   paso.quitados.push_back({antes, Ref<GameObject>(obj)});
   paso.creados.push_back(nuevo);
   cambiarReferencia(obj, nuevo);
   m_editorLayer->removeObject(obj, true);
   hechos++;
  }
  aviso(fmt::format("{} objetos en el grupo {}", hechos, grupo));
  return grupo;
 }

 // ================= Seleccion y optimizacion =================
 std::vector<GameObject*> dibujo() {
  std::vector<GameObject*> lista;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (obj->m_baseColor && opacidadTrazo(obj->m_baseColor->m_colorID) >= 0.f) lista.push_back(obj);
  }
  return lista;
 }

 void seleccionarTodo() {
  if (activo()) cambiarModo(false, false, false);
  auto lista = dibujo();
  if (lista.empty()) return aviso("No hay dibujo");
  auto arr = CCArray::create();
  for (auto obj : lista) arr->addObject(obj);
  this->deselectAll();
  this->selectObjects(arr, true);
  this->updateButtons();
 }

 void quitar(GameObject* obj) {
  for (auto pila : {&m_fields->historial, &m_fields->futuro}) {
   for (auto& paso : *pila) {
    auto& v = paso.creados;
    v.erase(std::remove_if(v.begin(), v.end(), [obj](Ref<GameObject> const& r) { return r.data() == obj; }), v.end());
   }
  }
  m_editorLayer->removeObject(obj, true);
 }

 // Une bloques cuadrados (ID 211) opacos, sin giro, del mismo color, que se tocan en linea
 int unir(bool horizontal) {
  std::map<std::string, std::vector<std::pair<Franja, GameObject*>>> grupos;
  for (auto obj : dibujo()) {
   auto base = obj->m_baseColor;
   if (obj->m_objectID != 211 || base->m_colorID != 1011 || std::abs(obj->getRotation()) > 0.5f) continue;
   CCPoint p = obj->getPosition();
   float w = 30.f * std::abs(obj->getScaleX()), h = 30.f * std::abs(obj->getScaleY());
   Franja r = horizontal ? Franja{p.x - w / 2, p.x + w / 2, p.y - h / 2, p.y + h / 2}
         : Franja{p.y - h / 2, p.y + h / 2, p.x - w / 2, p.x + w / 2};
   auto k = fmt::format("{} {:.0f} {:.2f} {:.2f} {} {} {}", obj->m_editorLayer, base->m_hsv.h,
    base->m_hsv.s, base->m_hsv.v, std::round(r.y0 * 2), std::round(r.y1 * 2), base->m_usesHSV);
   grupos[k].push_back({r, obj});
  }
  int quitados = 0;
  for (auto& par : grupos) {
   auto& v = par.second;
   std::sort(v.begin(), v.end(), [](auto const& a, auto const& b) { return a.first.x0 < b.first.x0; });
   for (size_t i = 0; i < v.size();) {
    Franja u = v[i].first;
    size_t j = i + 1;
    while (j < v.size() && v[j].first.x0 <= u.x1 + 0.5f) u.x1 = std::max(u.x1, v[j++].first.x1);
    if (j > i + 1) {
     GameObject* viejo = v[i].second;
     float largo = u.x1 - u.x0, ancho = u.y1 - u.y0;
     CCPoint centro = horizontal ? CCPoint{(u.x0 + u.x1) / 2, (u.y0 + u.y1) / 2}
            : CCPoint{(u.y0 + u.y1) / 2, (u.x0 + u.x1) / 2};
     auto nuevo = m_editorLayer->createObject(211, centro, true);
     if (nuevo) {
      estirar(nuevo, (horizontal ? largo : ancho) / 30.f, (horizontal ? ancho : largo) / 30.f);
      nuevo->m_editorLayer = viejo->m_editorLayer;
      nuevo->m_zOrder = viejo->m_zOrder;
      for (auto parte : {nuevo->m_baseColor, nuevo->m_detailColor}) {
       if (!parte) continue;
       parte->m_colorID = 1011;
       parte->m_hsv = viejo->m_baseColor->m_hsv;
       parte->m_usesHSV = viejo->m_baseColor->m_usesHSV;
      }
      for (size_t k = i; k < j; k++) quitar(v[k].second);
      quitados += static_cast<int>(j - i) - 1;
     }
    }
    i = j;
   }
  }
  return quitados;
 }

 void optimizarTodo() {
  this->deselectAll();
  int n = unir(true);
  n += unir(false);
  aviso(fmt::format("Optimizado: {} objetos menos", n));
 }

 // ================= Unir trazos (link del juego) =================
 void unirLista(std::vector<GameObject*> const& lista, bool unirlos) {
  if (lista.empty()) return aviso("No hay nada para unir");
  auto arr = CCArray::create();
  for (auto obj : lista) arr->addObject(obj);
  m_editorLayer->ungroupStickyObjects(arr);
  if (unirlos) m_editorLayer->groupStickyObjects(arr);
 }

 void unirUltimo() {
  auto f = m_fields.self();
  if (f->historial.empty()) return aviso("No hay trazo para unir");
  std::vector<GameObject*> lista;
  for (auto& r : f->historial.back().creados) {
   if (r->m_objectID != 2903 && m_editorLayer->m_objects->containsObject(r.data())) lista.push_back(r.data());
  }
  if (lista.size() > 1) unirLista(lista, true);
 }

 // ================= FX y difuminado =================
 // La seleccion si hay, si no el dibujo de la capa actual
 std::vector<GameObject*> objetivos() {
  auto f = m_fields.self();
  std::vector<GameObject*> lista;
  if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) {
    if (obj->m_baseColor) lista.push_back(obj);
   }
  }
  if (lista.empty()) {
   for (auto obj : dibujo()) if (obj->m_editorLayer == f->capa) lista.push_back(obj);
  }
  return lista;
 }

 void pintar(GameObject* obj, ccColor3B c, int canal = 0) {
  auto hsv = rgbAHSV(c);
  while (hsv.h > 180.f) hsv.h -= 360.f;
  for (auto parte : {obj->m_baseColor, obj->m_detailColor}) {
   if (!parte) continue;
   if (canal) parte->m_colorID = canal;
   else if (m_fields->canalesTrig.count(parte->m_colorID) || opacidadTrazo(parte->m_colorID) < 0.f) parte->m_colorID = 1011;
   parte->m_hsv = hsv;
   parte->m_usesHSV = true;
  }
 }

 // Aplica un cambio y vuelve a crear el objeto para que se vea, guardando el original.
 // El cambio devuelve cuanto hay que mover el objeto.
 template <class Cambio>
 void modificar(GameObject* obj, Paso& paso, Cambio cambio) {
  std::string antes = obj->getSaveString(m_editorLayer);
  CCPoint mover = cambio(obj);
  std::string despues = obj->getSaveString(m_editorLayer);
  auto nuevos = m_editorLayer->createObjectsFromString(moverTexto(despues, mover.x, mover.y) + ";", true, true);
  if (!nuevos || nuevos->count() == 0) return;
  auto nuevo = static_cast<GameObject*>(nuevos->objectAtIndex(0));
  reponerCanal(nuevo);
  paso.quitados.push_back({antes, Ref<GameObject>(obj)});
  paso.creados.push_back(nuevo);
  cambiarReferencia(obj, nuevo);
  m_editorLayer->removeObject(obj, true);
 }

 bool revisarCantidad(std::vector<GameObject*> const& lista) {
  if (lista.empty()) { aviso("No hay dibujo en esta capa"); return false; }
  if (lista.size() > 2000) { aviso("Demasiados objetos: selecciona menos (max 2000)"); return false; }
  return true;
 }

 // Sombra, borde, neon y desenfoque: copias detras del dibujo
 void fxCopias(int cual) { fxCopias(cual, objetivos()); }

 void fxCopias(int cual, std::vector<GameObject*> const& lista) {
  auto f = m_fields.self();
  if (!revisarCantidad(lista)) return;
  this->deselectAll();
  auto& paso = nuevoPaso();
  float k = f->fuerza / 100.f;
  float luz = f->luz * 0.0174533f;
  int calidad = static_cast<int>(f->calidad);
  int limite = static_cast<int>(f->maxObj) * 3;
  auto copia = [&](GameObject* obj, float dx, float dy, float escala, float opacidad, bool glow) -> GameObject* {
   if (static_cast<int>(paso.creados.size()) >= limite) return nullptr;
   auto texto = moverTexto(std::string(obj->getSaveString(m_editorLayer)), dx, dy) + ";";
   auto nuevos = m_editorLayer->createObjectsFromString(texto, true, true);
   if (!nuevos || nuevos->count() == 0) return nullptr;
   auto n = static_cast<GameObject*>(nuevos->objectAtIndex(0));
   if (escala != 1.f) estirar(n, obj->getScaleX() * escala, obj->getScaleY() * escala);
   n->m_zOrder = obj->m_zOrder - 1;
   int nivel = std::clamp(static_cast<int>(std::round(opacidad * 20)), 1, 20);
   int canal = glow ? 940 + nivel : (nivel == 20 ? 1011 : 900 + nivel);
   if (canal != 1011) prepararCanal(canal, {255, 255, 255}, nivel / 20.f, glow);
   for (auto parte : {n->m_baseColor, n->m_detailColor}) if (parte) parte->m_colorID = canal;
   paso.creados.push_back(n);
   return n;
  };
  for (auto obj : lista) {
   ccColor3B propio = colorDe(obj);
   if (cual == FX_SOMBRA) {
    float d = 3.f + 20.f * k;
    if (auto n = copia(obj, -std::cos(luz) * d, -std::sin(luz) * d, 1.f, 0.5f, false)) pintar(n, {0, 0, 0});
   } else if (cual == FX_BORDE) {
    float d = 1.f + 6.f * k;
    for (int i = 0; i < std::max(4, calidad); i++) {
     float g = i * 6.2831853f / std::max(4, calidad);
     if (auto n = copia(obj, std::cos(g) * d, std::sin(g) * d, 1.f, 1.f, false)) pintar(n, f->color2);
    }
   } else {
    bool glow = cual == FX_NEON;
    int capas = std::clamp(calidad / 2, 1, 4);
    for (int i = capas; i >= 1; i--) {
     float escala = 1.f + (0.3f + 1.7f * k) * i / capas;
     if (auto n = copia(obj, 0, 0, escala, 0.3f / i, glow)) pintar(n, propio);
    }
   }
  }
  // Recrea las copias para que tomen su color
  std::vector<Ref<GameObject>> copias = paso.creados;
  for (auto& r : copias) reconstruir(r.data());
  aviso(fmt::format("Efecto: {} copias", copias.size()));
 }

 // Filtros que cambian color o posicion
 void fxCambio(int cual) {
  auto f = m_fields.self();
  auto lista = objetivos();
  if (!revisarCantidad(lista)) return;
  this->deselectAll();
  float k = f->fuerza / 100.f;
  CCPoint centro = {0, 0};
  for (auto obj : lista) centro = centro + obj->getPosition();
  centro = centro * (1.f / lista.size());
  auto& paso = nuevoPaso();

  if (cual == FX_PIXEL) { // Una pieza cuadrada por celda
   float celda = 5.f + 25.f * k;
   std::map<std::pair<int, int>, GameObject*> celdas;
   for (auto obj : lista) {
    CCPoint p = obj->getPosition();
    celdas[{static_cast<int>(std::floor(p.x / celda)), static_cast<int>(std::floor(p.y / celda))}] = obj;
   }
   std::unordered_set<GameObject*> sirven;
   for (auto& par : celdas) sirven.insert(par.second);
   for (auto obj : lista) if (!sirven.count(obj)) quitarAnotando(obj, paso);
   for (auto& par : celdas) {
    CCPoint p = {(par.first.first + 0.5f) * celda, (par.first.second + 0.5f) * celda};
    modificar(par.second, paso, [&](GameObject* o) {
     CCPoint mover = p - o->getPosition();
     estirar(o, celda / 30.f, celda / 30.f);
     o->setRotation(0.f);
     return mover;
    });
   }
   return;
  }

  for (auto obj : lista) {
   modificar(obj, paso, [&](GameObject* o) -> CCPoint {
    if (cual == FX_ESPEJOH || cual == FX_ESPEJOV) {
     CCPoint p = o->getPosition();
     o->setRotation(-o->getRotation());
     return cual == FX_ESPEJOH ? CCPoint{2 * (centro.x - p.x), 0.f} : CCPoint{0.f, 2 * (centro.y - p.y)};
    }
    if (cual == FX_TEMBLOR) {
     return CCPoint{azar() * 15.f * k, azar() * 15.f * k};
    }
    ccColor3B c = colorDe(o);
    if (cual == FX_GRIS) {
     float g = c.r * 0.3f + c.g * 0.59f + c.b * 0.11f;
     c = {mezclar(c.r, g, k), mezclar(c.g, g, k), mezclar(c.b, g, k)};
    } else if (cual == FX_INVERTIR) {
     c = {mezclar(c.r, 255.f - c.r, k), mezclar(c.g, 255.f - c.g, k), mezclar(c.b, 255.f - c.b, k)};
    } else if (cual == FX_LUZ) {
     c = {mezclar(c.r, 255.f, k * 0.5f), mezclar(c.g, 255.f, k * 0.5f), mezclar(c.b, 255.f, k * 0.5f)};
    } else {
     auto hsv = rgbAHSV(c);
     if (cual == FX_TONO) hsv.h += 360.f * k;
     else hsv.v = std::clamp(hsv.v + azar() * k * 0.5f, 0.05f, 1.f);
     c = hsvARGB(hsv.h, hsv.s, hsv.v);
    }
    pintar(o, c);
    return CCPoint{0.f, 0.f};
   });
  }
 }

 GLubyte mezclar(float a, float b, float k) {
  return static_cast<GLubyte>(std::clamp(a + (b - a) * k, 0.f, 255.f));
 }

 // Cada objeto toma el promedio de color de sus vecinos
 void suavizar(std::vector<GameObject*> const& lista) {
  auto f = m_fields.self();
  if (!revisarCantidad(lista)) return;
  this->deselectAll();
  float k = f->fuerza / 100.f;
  float radio = radioDifuminar();
  std::vector<CCPoint> pos;
  std::vector<ccColor3B> col;
  for (auto obj : lista) { pos.push_back(obj->getPosition()); col.push_back(colorDe(obj)); }
  auto& paso = nuevoPaso();
  for (size_t i = 0; i < lista.size(); i++) {
   float r = 0, g = 0, b = 0;
   int n = 0;
   for (size_t j = 0; j < pos.size(); j++) {
    if (ccpDistance(pos[i], pos[j]) > radio) continue;
    r += col[j].r; g += col[j].g; b += col[j].b; n++;
   }
   if (n < 2) continue;
   ccColor3B nuevo = {mezclar(col[i].r, r / n, k), mezclar(col[i].g, g / n, k), mezclar(col[i].b, b / n, k)};
   if (nuevo.r == col[i].r && nuevo.g == col[i].g && nuevo.b == col[i].b) continue;
   modificar(lista[i], paso, [&](GameObject* o) { pintar(o, nuevo); return CCPoint{0.f, 0.f}; });
  }
 }

 float radioDifuminar() { return std::max(15.f, m_fields->tam * 60.f); }

 // Difuminar y moldear: mezclar, empujar, inflar, pinchar, remolino o glow
 void difuminarTrazo() {
  auto f = m_fields.self();
  if (f->trazo.size() < 2) return;
  if (f->modoDif == 6) return pintarCara(f->trazo.back());
  if (f->modoDif == 7) return moverPunta(f->trazo.front(), f->trazo.back());
  float radio = radioDifuminar();
  int modo = f->modoDif;
  bool soloDibujo = modo == 0 || modo == 5;
  CCPoint centro = f->trazo.front();
  std::vector<GameObject*> tocados;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (obj->m_editorLayer != f->capa) continue;
   if (soloDibujo && !(obj->m_baseColor && opacidadTrazo(obj->m_baseColor->m_colorID) >= 0.f)) continue;
   if (obj->m_objectID == 2903) continue;
   if (modo >= 2 && modo <= 4) {
    if (ccpDistance(obj->getPosition(), centro) <= radio) tocados.push_back(obj);
    continue;
   }
   for (auto& p : f->trazo) {
    if (ccpDistance(obj->getPosition(), p) <= radio) { tocados.push_back(obj); break; }
   }
  }
  if (tocados.empty()) return aviso("No hay objetos ahi en esta capa");
  if (modo == 0) return suavizar(tocados);
  if (modo == 5) return fxCopias(FX_NEON, tocados);
  if (!revisarCantidad(tocados)) return;
  this->deselectAll();
  auto& paso = nuevoPaso();
  CCPoint empuje = f->trazo.back() - f->trazo.front();
  float k = f->fuerza / 100.f;
  for (auto obj : tocados) {
   modificar(obj, paso, [&](GameObject* o) -> CCPoint {
    CCPoint pos = o->getPosition();
    if (modo == 1) {
     float cerca = radio;
     for (auto& p : f->trazo) cerca = std::min(cerca, ccpDistance(pos, p));
     return empuje * (k * (1.f - cerca / radio));
    }
    float peso = k * (1.f - ccpDistance(pos, centro) / radio);
    CCPoint d = pos - centro;
    if (modo == 2) return d * peso;
    if (modo == 3) return d * -peso;
    float g = peso * 3.14159f;
    o->setRotation(o->getRotation() - g * 57.29578f);
    return CCPoint{d.x * std::cos(g) - d.y * std::sin(g) - d.x, d.x * std::sin(g) + d.y * std::cos(g) - d.y};
   });
  }
 }

 // ================= Cristal: caras con degradado =================
 static ccColor3B sombra(ccColor3B c, float k) {
  auto t = [k](int v) { return static_cast<GLubyte>(std::clamp(k >= 0 ? v + (255 - v) * k : v * (1 + k), 0.f, 255.f)); };
  return {t(c.r), t(c.g), t(c.b)};
 }

 void linea(CCPoint a, CCPoint b) {
  CCPoint d = b - a, m = (a + b) * 0.5f;
  crearTexto(fmt::format("1,211,2,{},3,{},6,{},20,{},21,1011,24,9,25,100,128,{},129,0.03;",
   m.x, m.y, -std::atan2(d.y, d.x) * 57.29578f, m_fields->capa, ccpLength(d) / 30.f));
 }

 void guardarCaras() {
  std::string s;
  for (auto& k : m_fields->caras)
   s += fmt::format("{} {} {} {} {} {} {} {} ", k.p[0].x, k.p[0].y, k.p[1].x, k.p[1].y, k.p[2].x, k.p[2].y, k.c1, k.c2);
  Mod::get()->setSavedValue<std::string>(clave("caras"), s);
 }

 void crearCristal(std::vector<CCPoint> const& t) {
  auto f = m_fields.self();
  float tol = 6.f;
  auto p = simplificar(t, tol);
  while (p.size() > 9) p = simplificar(t, tol += 3.f);
  if (p.size() > 3 && ccpDistance(p.front(), p.back()) < 25.f) p.pop_back();
  if (p.size() < 3) return aviso("Dibuja una forma mas grande");
  CCPoint centro = {0, 0};
  for (auto& q : p) centro = centro + q;
  centro = centro * (1.f / p.size());
  // La punta del cristal queda corrida, no justo en el medio
  centro = centro + (p[0] - centro) * 0.35f;
  int numero = Mod::get()->getSavedValue<int>(clave("grad"), 1);
  std::unordered_set<int> usados;
  int vc = vertice(centro, usados);
  std::vector<int> v;
  for (auto& q : p) v.push_back(vertice(q, usados));
  static float const LUZ[] = {0.45f, 0.1f, 0.65f, -0.1f, 0.3f};
  float xmin = p[0].x, xmax = xmin;
  for (auto& q : p) { xmin = std::min(xmin, q.x); xmax = std::max(xmax, q.x); }
  for (size_t i = 0; i < p.size(); i++) {
   size_t j = (i + 1) % p.size();
   int c1, c2;
   if (f->pastel) {
    // De rosa (izquierda) a lila (derecha), con cada cara un poco distinta
    float k = ((p[i].x + p[j].x) / 2 - xmin) / std::max(1.f, xmax - xmin);
    ccColor3B base = {mezclar(255, 185, k), mezclar(165, 185, k), mezclar(240, 255, k)};
    c1 = canalNuevo(sombra(base, 0.15f + LUZ[i % 5]));
    c2 = canalNuevo(sombra(base, LUZ[(i + 2) % 5] * 0.4f));
   } else {
    c1 = canalNuevo(sombra(f->color, LUZ[i % 5]));
    c2 = canalNuevo(sombra(f->color2, LUZ[(i + 2) % 5]));
   }
   triggerGradiente(c1, c2, vc, vc, v[i], v[j], numero++);
   f->caras.push_back({{centro, p[i], p[j]}, c1, c2});
  }
  if (f->bordes) {
   for (size_t i = 0; i < p.size(); i++) {
    linea(p[i], p[(i + 1) % p.size()]);
    linea(centro, p[i]);
   }
  }
  Mod::get()->setSavedValue<int>(clave("grad"), numero);
  guardarCaras();
  m_editorLayer->updateGradientLayers();
 }

 void pintarCara(CCPoint q) {
  auto f = m_fields.self();
  auto lado = [q](CCPoint a, CCPoint b) { return (b.x - a.x) * (q.y - a.y) - (b.y - a.y) * (q.x - a.x); };
  for (auto it = f->caras.rbegin(); it != f->caras.rend(); ++it) {
   float x = lado(it->p[0], it->p[1]), y = lado(it->p[1], it->p[2]), z = lado(it->p[2], it->p[0]);
   if (!((x >= 0 && y >= 0 && z >= 0) || (x <= 0 && y <= 0 && z <= 0))) continue;
   prepararCanal(it->c1, f->color, 1.f, false);
   prepararCanal(it->c2, f->color2, 1.f, false);
   m_editorLayer->updateGradientLayers();
   return;
  }
  aviso("Toca adentro de una cara del cristal");
 }

 // Mueve las esquinas de los gradientes y rehace los bordes que llegan a ese punto
 void moverPunta(CCPoint desde, CCPoint hasta) {
  auto f = m_fields.self();
  float mejor = 20.f;
  CCPoint punta;
  bool hay = false;
  for (auto& k : f->caras)
   for (auto& q : k.p)
    if (ccpDistance(q, desde) < mejor) { mejor = ccpDistance(q, desde); punta = q; hay = true; }
  if (!hay) return aviso("Empeza a arrastrar desde una esquina");
  std::vector<GameObject*> puntos, bordes;
  std::vector<std::pair<CCPoint, CCPoint>> nuevas;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (obj->m_objectID == 899 || obj->m_objectID == 901 || obj->m_objectID == 2903) continue;
   if (obj->m_objectID == 211 && obj->getScaleY() < 0.05f) {
    float g = -obj->getRotation() * 0.0174533f;
    CCPoint d = CCPoint{std::cos(g), std::sin(g)} * (std::abs(obj->getScaleX()) * 15.f);
    CCPoint a = obj->getPosition() - d, b = obj->getPosition() + d;
    bool ta = ccpDistance(a, punta) < 1.5f, tb = ccpDistance(b, punta) < 1.5f;
    if (ta || tb) {
     bordes.push_back(obj);
     nuevas.push_back({ta ? hasta : a, tb ? hasta : b});
    }
   } else if (ccpDistance(obj->getPosition(), punta) < 0.5f) puntos.push_back(obj);
  }
  this->deselectAll();
  auto& paso = nuevoPaso();
  for (auto obj : puntos) modificar(obj, paso, [&](GameObject* o) -> CCPoint { return hasta - punta; });
  for (auto obj : bordes) {
   paso.quitados.push_back({std::string(obj->getSaveString(m_editorLayer)), Ref<GameObject>(obj)});
   m_editorLayer->removeObject(obj, true);
  }
  for (auto& n : nuevas) linea(n.first, n.second);
  for (auto& k : f->caras)
   for (auto& q : k.p)
    if (ccpDistance(q, punta) < 0.5f) q = hasta;
  guardarCaras();
  m_editorLayer->updateGradientLayers();
 }

 // ================= Gema lista (figura tipo cristal) =================
 void crearGema() {
  // Puntos sacados de la foto de ejemplo (y hacia abajo)
  static const float PUNTOS[8][2] = {{238, 183}, {280, 140}, {460, 63}, {524, 68}, {463, 146}, {324, 213}, {325, 131}, {288, 158}};
  static const int CARAS[8][3] = {{0, 1, 7}, {0, 7, 5}, {7, 1, 6}, {7, 6, 5}, {6, 1, 2}, {6, 2, 3}, {6, 3, 4}, {6, 4, 5}};
  static const ccColor3B TONOS[8][2] = {
   {{255, 190, 245}, {245, 175, 240}}, {{255, 160, 235}, {255, 195, 250}}, {{255, 215, 250}, {240, 180, 245}},
   {{250, 220, 255}, {215, 195, 255}}, {{220, 195, 255}, {200, 185, 250}}, {{240, 232, 255}, {215, 205, 252}},
   {{225, 210, 255}, {195, 180, 250}}, {{205, 200, 255}, {180, 180, 250}}
  };
  auto win = CCDirector::get()->getWinSize();
  float ancho = win.width * 0.55f;
  std::vector<CCPoint> p;
  for (auto& q : PUNTOS) {
   CCPoint pantalla = {win.width / 2 + (q[0] - 381) / 286.f * ancho, win.height / 2 + 20 - (q[1] - 138) / 286.f * ancho};
   p.push_back(enElNivel(pantalla));
  }
  this->deselectAll();
  nuevoPaso();
  int numero = Mod::get()->getSavedValue<int>(clave("grad"), 1);
  std::unordered_set<int> usados;
  std::vector<int> v;
  for (auto& q : p) v.push_back(vertice(q, usados));
  std::vector<std::pair<int, int>> bordes;
  for (int i = 0; i < 8; i++) {
   auto& t = CARAS[i];
   int c1 = canalNuevo(TONOS[i][0]), c2 = canalNuevo(TONOS[i][1]);
   triggerGradiente(c1, c2, v[t[0]], v[t[0]], v[t[1]], v[t[2]], numero++);
   m_fields->caras.push_back({{p[t[0]], p[t[1]], p[t[2]]}, c1, c2});
   for (int j = 0; j < 3; j++) {
    std::pair<int, int> borde = std::minmax(t[j], t[(j + 1) % 3]);
    if (std::find(bordes.begin(), bordes.end(), borde) == bordes.end()) bordes.push_back(borde);
   }
  }
  if (m_fields->bordes) for (auto& e : bordes) linea(p[e.first], p[e.second]);
  Mod::get()->setSavedValue<int>(clave("grad"), numero);
  guardarCaras();
  m_editorLayer->updateGradientLayers();
 }

 // ================= Link, boton flotante y toque =================
 bool hayLink() {
  return !m_fields->abierto && !activo() && m_linkBtn && m_linkBtn->isVisible() && m_linkBtn->getParent() && m_linkBtn->getParent()->isVisible();
 }

 CCPoint posLink() {
  return m_fields->raiz->convertToNodeSpace(m_linkBtn->getParent()->convertToWorldSpace(m_linkBtn->getPosition()));
 }

 void unirSeleccion() {
  std::vector<GameObject*> lista;
  if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  if (lista.size() < 2) return aviso("Selecciona dos o mas objetos");
  unirLista(lista, true);
  aviso(fmt::format("{} objetos unidos", lista.size()));
 }

 CCPoint posToque() { return m_fields->flotante + CCPoint{46.f, 0.f}; }
 CCPoint posAgarre() {
  auto win = CCDirector::get()->getWinSize();
  float e = std::min(1.f, (win.width - 50) / (m_fields->huecos * 44.f));
  return m_fields->barra - CCPoint{m_fields->huecos * 22.f * e + 13.f, 0.f};
 }

 // Boton redondo del mod, boton de toque instantaneo y agarradera de la barra
 void dibujarExtras(CCPoint fl) {
  auto f = m_fields.self();
  f->extras->removeAllChildren();
  auto boton = [&](const char* fondo, CCPoint pos, float tam, const char* icono, const char* letras) {
   auto caja = NineSlice::create(fondo);
   caja->setScale(0.7f);
   caja->setContentSize({tam / 0.7f, tam / 0.7f});
   caja->setAnchorPoint({0.5f, 0.5f});
   caja->setPosition(pos);
   f->extras->addChild(caja);
   if (icono) {
    if (auto marco = CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(icono)) {
     auto spr = CCSprite::createWithSpriteFrame(marco);
     auto t = spr->getContentSize();
     spr->setScale(tam * 0.7f / std::max({1.f, t.width, t.height}));
     spr->setPosition(pos);
     f->extras->addChild(spr, 1);
    }
   }
   if (letras) {
    auto l = CCLabelBMFont::create(letras, "bigFont.fnt");
    l->limitLabelWidth(tam - 6, 0.4f, 0.1f);
    l->setPosition(pos);
    f->extras->addChild(l, 2);
   }
  };
  boton(f->abierto ? "GJ_button_02.png" : "GJ_button_01.png", fl, 38.f, "GJ_paintBtn_001.png", nullptr);
  boton(f->toque ? "GJ_button_02.png" : "GJ_button_04.png", posToque(), 30.f, nullptr, f->toque ? "YA" : "Toque");
  boton(f->editBarra ? "GJ_button_02.png" : "GJ_button_04.png", posAgarre(), 22.f, nullptr, "=");
 }

 void alternarToque() {
  auto f = m_fields.self();
  f->toque = !f->toque;
  Mod::get()->setSavedValue<bool>("toque", f->toque);
  if (f->toque) f->cbsAntes = m_editorLayer->m_clickBetweenSteps;
  m_editorLayer->m_clickBetweenSteps = f->toque ? true : f->cbsAntes;
  aviso(f->toque ? "Toque instantaneo activado" : "Toque instantaneo apagado");
  actualizar();
 }

 // Hay una ventana abierta encima: no hay que robarle los toques
 bool tapado() {
  if (auto escena = CCDirector::get()->getRunningScene()) {
   for (auto n : CCArrayExt<CCNode*>(escena->getChildren())) if (typeinfo_cast<FLAlertLayer*>(n)) return true;
  }
  for (auto n : CCArrayExt<CCNode*>(m_editorLayer->getChildren()))
   if (typeinfo_cast<EditorPauseLayer*>(n) && n->isVisible()) return true;
  return false;
 }

 bool empezarFlotante(CCPoint p) {
  auto f = m_fields.self();
  if (!f->raiz->isVisible() || f->dedoUI || f->toqueUI || f->dedo1 || tapado()) return false;
  if (ccpDistance(p, f->flotante) <= 24.f) f->toqueUI = 7;
  else if (ccpDistance(p, posToque()) <= 18.f) f->toqueUI = 9;
  else if (ccpDistance(p, posAgarre()) <= 16.f) {
   f->toqueUI = 8;
   f->agarre = f->barra - p;
  } else return false;
  f->inicioToque = p;
  f->movido = false;
  return true;
 }

 // ================= Jugar solo (prueba del editor) =================
 void soltarSalto() {
  if (!m_fields->apretando) return;
  m_editorLayer->handleButton(false, 1, true);
  m_fields->apretando = false;
 }

 void jugarSolo(float dt) {
  auto f = m_fields.self();
  auto jugador = m_editorLayer->m_player1;
  if (!f->autobot || !jugador || m_editorLayer->m_playbackMode != PlaybackMode::Playing) {
   f->antesX = 0.f;
   return soltarSalto();
  }
  CCPoint p = jugador->getPosition();
  float v = f->antesX > 0.f && dt > 0.f ? std::abs(p.x - f->antesX) / dt : 311.f;
  f->antesX = p.x;
  float dir = jugador->m_isUpsideDown ? -1.f : 1.f;
  float mira = std::clamp(v, 200.f, 800.f) * 0.14f;
  bool volando = jugador->m_isShip || jugador->m_isDart || jugador->m_isBird;
  bool saltar = false;
  std::vector<std::pair<float, float>> tapado;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (std::abs(obj->getPositionX() - p.x) > 300.f) continue;
   bool pincho = obj->m_objectType == GameObjectType::Hazard || obj->m_objectType == GameObjectType::AnimatedHazard;
   bool bloque = obj->m_objectType == GameObjectType::Solid;
   if (!pincho && !bloque) continue;
   auto r = obj->getObjectRect();
   float falta = r.getMinX() - (p.x + 15.f);
   if (volando) {
    if (r.getMaxX() >= p.x - 15.f && falta < mira * 2.f) tapado.push_back({r.getMinY() - 16.f, r.getMaxY() + 16.f});
    continue;
   }
   if (falta < -5.f || falta > (pincho ? mira : mira * 1.15f)) continue;
   // Altura medida "hacia arriba" del jugador, tambien con gravedad invertida
   float alto = dir > 0 ? r.getMaxY() - p.y : p.y - r.getMinY();
   float bajo = dir > 0 ? r.getMinY() - p.y : p.y - r.getMaxY();
   if (alto > (pincho ? -16.f : -8.f) && bajo < 14.f) saltar = true;
  }
  if (volando) {
   // Busca el hueco libre mas cercano y apunta a su centro
   std::sort(tapado.begin(), tapado.end());
   float desde = p.y - 200.f, meta = p.y, mejor = 1e9f;
   auto probar = [&](float a, float b) {
    if (b - a < 4.f) return;
    float c = b - a > 90.f ? std::clamp(p.y, a + 45.f, b - 45.f) : (a + b) / 2;
    if (std::abs(c - p.y) < mejor) { mejor = std::abs(c - p.y); meta = c; }
   };
   for (auto& t : tapado) { probar(desde, t.first); desde = std::max(desde, t.second); }
   probar(desde, p.y + 200.f);
   meta = std::max(meta, 105.f);
   saltar = (meta - p.y) * dir > 0.f;
   if (jugador->m_isBird && f->apretando) saltar = false; // el UFO necesita toques sueltos
  }
  if (saltar && !f->apretando) {
   m_editorLayer->handleButton(true, 1, true);
   f->apretando = true;
  } else if (!saltar) soltarSalto();
 }

 // ================= Galeria =================
 // Cambia X (clave 2) e Y (clave 3) de un objeto guardado
 std::string moverTexto(std::string const& objeto, float dx, float dy) {
  std::stringstream ss(objeto);
  std::string k, v, res;
  while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) {
   if (k == "2") v = fmt::format("{}", std::strtof(v.c_str(), nullptr) + dx);
   if (k == "3") v = fmt::format("{}", std::strtof(v.c_str(), nullptr) + dy);
   if (!res.empty()) res += ",";
   res += k + "," + v;
  }
  return res;
 }

 // Color que se ve en una parte (base o detalle) de un objeto
 ccColor3B colorParte(GameObject* obj, GJSpriteColor* parte) {
  if (parte == obj->m_baseColor) return colorDe(obj);
  int id = parte->m_colorID != 0 ? parte->m_colorID : parte->m_defaultColorID;
  ccColor3B base = {255, 255, 255};
  if (m_fields->canalesTrig.count(id) || opacidadTrazo(id) < 0.f)
   if (auto c = m_editorLayer->m_effectManager->getColorAction(id)) base = c->m_color;
  if (!parte->m_usesHSV) return base;
  auto v = rgbAHSV(base);
  auto a = parte->m_hsv;
  float s = a.absoluteSaturation ? v.s + a.s : v.s * a.s;
  float br = a.absoluteBrightness ? v.v + a.v : v.v * a.v;
  return hsvARGB(v.h + a.h, std::clamp(s, 0.f, 1.f), std::clamp(br, 0.f, 1.f));
 }

 // El color queda dentro del objeto (blanco + HSV), asi no depende de ningun canal
 void fijarColor(GameObject* obj, GJSpriteColor* parte, Campos& c, const char* kCanal, const char* kUsa, const char* kHsv) {
  if (!parte) return;
  int id = parte->m_colorID;
  bool propio = opacidadTrazo(id) >= 0.f || (id > 0 && id < 1000);
  if (!propio) return;
  float op = opacidadTrazo(id);
  bool glow = id > 940 && id <= 960;
  if (op < 0.f || m_fields->canalesTrig.count(id)) {
   if (auto a = m_editorLayer->m_effectManager->getColorAction(id)) { op = a->m_toOpacity; glow = a->m_blending; }
   else op = 1.f;
  }
  auto hsv = rgbAHSV(colorParte(obj, parte));
  while (hsv.h > 180.f) hsv.h -= 360.f;
  while (hsv.h < -180.f) hsv.h += 360.f;
  int nivel = std::clamp(static_cast<int>(std::round(op * 20)), 1, 20);
  int canal = glow ? 940 + nivel : (nivel == 20 ? 1011 : 900 + nivel);
  ponerCampo(c, kCanal, fmt::format("{}", canal));
  ponerCampo(c, kUsa, "1");
  ponerCampo(c, kHsv, fmt::format("{:.2f}a{:.3f}a{:.3f}a1a0", hsv.h, hsv.s, hsv.v));
 }

 // Guarda la seleccion o, si no hay, todo el dibujo (con sus degradados)
 void guardarDibujo() {
  std::vector<GameObject*> lista;
  if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  bool todo = lista.empty();
  if (todo) lista = dibujo();

  // Suma los triggers de degradado y sus puntos
  std::map<int, std::vector<GameObject*>> porGrupo;
  std::vector<std::pair<GameObject*, Campos>> degradados;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   auto c = leerCampos(std::string(obj->getSaveString(m_editorLayer)));
   for (int g : gruposDe(c)) porGrupo[g].push_back(obj);
   if (obj->m_objectID == 2903) degradados.push_back({obj, c});
  }
  std::unordered_set<GameObject*> puestos(lista.begin(), lista.end());
  auto sumar = [&](GameObject* o) { if (puestos.insert(o).second) lista.push_back(o); };
  for (auto& d : degradados) {
   bool usar = todo || puestos.count(d.first) > 0;
   for (auto k : {"203", "204", "205", "206"})
    for (auto o : porGrupo[entero(campo(d.second, k))]) if (puestos.count(o)) usar = true;
   if (!usar) continue;
   sumar(d.first);
   for (auto k : {"203", "204", "205", "206"})
    for (auto o : porGrupo[entero(campo(d.second, k))]) sumar(o);
  }
  if (lista.empty()) return aviso("No hay nada para guardar");
  if (lista.size() > 4000) return aviso("Demasiados objetos (max 4000)");

  CCPoint centro = {0, 0};
  int cuenta = 0;
  for (auto obj : lista) if (obj->m_objectID != 2903) { centro = centro + obj->getPosition(); cuenta++; }
  centro = centro * (1.f / std::max(1, cuenta));

  std::string datos, colores;
  std::unordered_set<int> canales;
  for (auto obj : lista) {
   auto c = leerCampos(std::string(obj->getSaveString(m_editorLayer)));
   if (obj->m_objectID == 2903) {
    for (auto k : {"21", "22"}) {
     int id = entero(campo(c, k));
     if (id <= 0 || id >= 1000 || !canales.insert(id).second) continue;
     auto a = m_editorLayer->m_effectManager->getColorAction(id);
     if (!a) continue;
     colores += fmt::format("{} {} {} {} {} {} ", id, int(a->m_color.r), int(a->m_color.g), int(a->m_color.b),
      a->m_toOpacity, a->m_blending ? 1 : 0);
    }
   } else if (obj->m_objectID != 899) {
    fijarColor(obj, obj->m_baseColor, c, "21", "41", "43");
    fijarColor(obj, obj->m_detailColor, c, "22", "42", "44");
   }
   datos += moverTexto(escribirCampos(c), -centro.x, -centro.y) + ";";
  }
  Mod::get()->setSavedValue<std::string>(fmt::format("dib{}", m_fields->ranura), datos);
  Mod::get()->setSavedValue<std::string>(fmt::format("dibc{}", m_fields->ranura), colores);
  aviso(fmt::format("Guardados {} objetos en la ranura {}", lista.size(), m_fields->ranura + 1));
 }

 // Pone lo guardado en el centro de la pantalla
 void insertarDibujo() {
  auto f = m_fields.self();
  auto datos = Mod::get()->getSavedValue<std::string>(fmt::format("dib{}", f->ranura), "");
  if (datos.empty()) return aviso("Ranura vacia");
  auto win = CCDirector::get()->getWinSize();
  CCPoint c = enElNivel(CCPoint{win.width / 2, win.height / 2});

  // Cada color de degradado va a un canal nuevo para no pisar otros
  std::map<int, int> canal;
  std::stringstream sc(Mod::get()->getSavedValue<std::string>(fmt::format("dibc{}", f->ranura), ""));
  int id, r, g, bl, glow;
  float op;
  while (sc >> id >> r >> g >> bl >> op >> glow) {
   ccColor3B col = {static_cast<GLubyte>(r), static_cast<GLubyte>(g), static_cast<GLubyte>(bl)};
   if (id > 900 && id <= 960) { prepararCanal(id, col, op, glow); continue; }
   int destino = canalNuevo(col);
   prepararCanal(destino, col, op, glow);
   canal[id] = destino;
  }

  std::vector<Campos> objetos;
  std::stringstream ss(datos);
  std::string objeto;
  while (std::getline(ss, objeto, ';')) objetos.push_back(leerCampos(objeto));

  // Grupos nuevos para las esquinas: si no, la copia se estira hasta el original
  std::map<int, int> grupo;
  std::unordered_set<int> usados;
  for (auto& o : objetos) {
   if (campo(o, "1") != "2903") continue;
   for (auto k : {"203", "204", "205", "206"}) {
    int v = entero(campo(o, k));
    if (!v || grupo.count(v)) continue;
    int n = m_editorLayer->getNextFreeGroupID(usados);
    usados.insert(n);
    grupo[v] = n;
   }
  }

  int numero = Mod::get()->getSavedValue<int>(clave("grad"), 1);
  std::string todo;
  for (auto& o : objetos) {
   bool grad = campo(o, "1") == "2903";
   if (!campo(o, "57").empty()) {
    std::string nuevos;
    for (int v : gruposDe(o)) {
     if (!nuevos.empty()) nuevos += ".";
     nuevos += fmt::format("{}", grupo.count(v) ? grupo[v] : v);
    }
    ponerCampo(o, "57", nuevos);
   }
   if (grad) {
    for (auto k : {"203", "204", "205", "206"}) {
     int v = entero(campo(o, k));
     if (grupo.count(v)) ponerCampo(o, k, fmt::format("{}", grupo[v]));
    }
    for (auto k : {"21", "22"}) {
     int v = entero(campo(o, k));
     if (canal.count(v)) ponerCampo(o, k, fmt::format("{}", canal[v]));
    }
    // El trigger va al comienzo del nivel para que se active enseguida
    ponerCampo(o, "2", fmt::format("{}", 3 + numero % 25));
    ponerCampo(o, "3", fmt::format("{}", 315 + (numero / 40) * 30));
    ponerCampo(o, "209", fmt::format("{}", numero++));
    std::pair<int, int> par = {entero(campo(o, "21")), entero(campo(o, "22"))};
    if (std::find(f->grads.begin(), f->grads.end(), par) == f->grads.end()) f->grads.push_back(par);
    todo += escribirCampos(o) + ";";
   } else todo += moverTexto(escribirCampos(o), c.x, c.y) + ";";
  }
  Mod::get()->setSavedValue<int>(clave("grad"), numero);
  auto nuevos = m_editorLayer->createObjectsFromString(todo, true, true);
  if (!nuevos) return;
  auto& paso = nuevoPaso();
  for (auto obj : CCArrayExt<GameObject*>(nuevos)) {
   paso.creados.push_back(obj);
   reponerCanal(obj);
  }
  m_editorLayer->updateGradientLayers();
 }

 // ================= Triggers de color =================
 void ponerTrigger(CCPoint pos, int canal, ccColor3B c, float op = 1.f, bool glow = false) {
  auto texto = fmt::format("1,899,2,{},3,{},7,{},8,{},9,{},10,0,17,{},23,{},35,{:.2f};",
   pos.x, pos.y - 90.f, int(c.r), int(c.g), int(c.b), glow ? 1 : 0, canal, op);
  m_editorLayer->createObjectsFromString(texto, true, true);
 }

 void triggerActual() {
  auto win = CCDirector::get()->getWinSize();
  int canal = 500 + m_fields->ranura;
  prepararCanal(canal, m_fields->color, 1.f, false);
  ponerTrigger(enElNivel(CCPoint{win.width / 2, win.height / 2}), canal, m_fields->color);
  aviso(fmt::format("Trigger del canal {}", canal));
 }

 // Un canal y un trigger por cada color exacto. Si el color ya tiene canal, lo reusa
 void crearTriggers() {
  auto f = m_fields.self();
  std::vector<GameObject*> lista;
  if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  if (lista.empty()) lista = dibujo();
  if (lista.empty()) return aviso("No hay nada");
  if (lista.size() > 2000) return aviso("Demasiados objetos (max 2000)");
  this->deselectAll();
  int nuevos = 0, cambiados = 0;
  int siguiente = Mod::get()->getSavedValue<int>(clave("canal"), 600);
  for (auto obj : lista) {
   if (!obj->m_baseColor) continue;
   int id = obj->m_baseColor->m_colorID;
   if (f->canalesTrig.count(id)) continue;
   float op = opacidadTrazo(id);
   if (op < 0.f) op = 1.f;
   bool glow = id > 940 && id <= 960;
   ccColor3B c = colorDe(obj);
   auto k = fmt::format("{}_{}_{}_{:.2f}_{}", int(c.r), int(c.g), int(c.b), op, glow ? 1 : 0);
   int canal = 0;
   auto it = f->trigs.find(k);
   if (it != f->trigs.end()) canal = it->second;
   else {
    if (siguiente > 890) { aviso("No quedan canales libres"); break; }
    canal = siguiente++;
    f->trigs[k] = canal;
    f->canalesTrig.insert(canal);
    prepararCanal(canal, c, op, glow);
    // En columnas de 10, antes del comienzo del nivel
    int n = static_cast<int>(f->trigs.size()) - 1;
    ponerTrigger(CCPoint{15.f + (n / 10) * 30.f, 105.f + (n % 10) * 30.f}, canal, c, op, glow);
    nuevos++;
   }
   for (auto parte : {obj->m_baseColor, obj->m_detailColor}) {
    if (!parte) continue;
    parte->m_colorID = canal;
    parte->m_usesHSV = false;
    parte->m_hsv.h = 0.f;
    parte->m_hsv.s = 1.f;
    parte->m_hsv.v = 1.f;
    parte->m_hsv.absoluteSaturation = false;
    parte->m_hsv.absoluteBrightness = false;
   }
   reconstruir(obj);
   cambiados++;
  }
  Mod::get()->setSavedValue<int>(clave("canal"), siguiente);
  std::string guardar;
  for (auto& par : f->trigs) guardar += fmt::format("{} {} ", par.second, par.first);
  Mod::get()->setSavedValue<std::string>(clave("trigs"), guardar);
  aviso(fmt::format("{} triggers nuevos, {} objetos", nuevos, cambiados));
 }

 // ================= Reparto de objetos en el trazo =================
 float perfil(float t) {
  auto f = m_fields.self();
  if (!f->acento) return f->tam;
  // Inicio, medio y final multiplican al tamano, asi la barra sirve siempre
  if (t < 0.5f) return f->tam * (f->ini + (f->med - f->ini) * t * 2);
  return f->tam * (f->med + (f->fin - f->med) * (t - 0.5f) * 2);
 }

 CCPoint enTrazo(std::vector<CCPoint> const& t, float d) {
  for (size_t i = 1; i < t.size(); i++) {
   float l = ccpDistance(t[i - 1], t[i]);
   if (d <= l && l > 0) return t[i - 1] + (t[i] - t[i - 1]) * (d / l);
   d -= l;
  }
  return t.back();
 }

 std::vector<Muestra> muestras(std::vector<CCPoint> const& t) {
  auto f = m_fields.self();
  std::vector<Muestra> res;
  float total = medir(t);
  int fijos = static_cast<int>(f->objetos);
  size_t tope = static_cast<size_t>(f->maxObj) / (f->tipo > 0 ? 3 : 1);
  float d = 0.f;
  while (res.size() < tope) {
   float k = total > 0 ? d / total : 0.f;
   if (fijos > 0) {
    k = fijos > 1 ? res.size() / float(fijos - 1) : 0.f;
    d = total * k;
   }
   float e = perfil(std::min(k, 1.f));
   CCPoint p = enTrazo(t, d);
   if (f->disp > 0) p = p + CCPoint{azar(), azar()} * (f->disp * 0.4f);
   res.push_back({p, e});
   if (fijos > 0) {
    if (static_cast<int>(res.size()) >= fijos) break;
    continue;
   }
   float paso = std::max(1.5f, 15.f * e) * f->separ;
   paso *= 1.f + azar() * 0.8f * f->sepAzar / 100.f;
   d += std::max(1.f, paso);
   if (d > total) break;
  }
  return res;
 }

 // ================= Dedos =================
 void reiniciar() {
  auto f = m_fields.self();
  f->trazo.clear();
  if (f->vista) f->vista->clear();
  f->dedo1 = f->dedo2 = nullptr;
  f->gesto = false;
 }

 CCPoint enElNivel(CCPoint pantalla) {
  return m_editorLayer->m_objectLayer->convertToNodeSpace(pantalla);
 }

 bool ccTouchBegan(CCTouch* toque, CCEvent* evento) {
  auto f = m_fields.self();
  CCPoint p = toque->getLocation();
  if (f->copiando) {
   f->dedoCopia = toque;
   copiarColor(enElNivel(p));
   return true;
  }
  if (!f->dedoUI && !f->dedo1 && tocarUI(p)) {
   f->dedoUI = toque;
   moverUI(p);
   return true;
  }
  if (!activo()) return EditorUI::ccTouchBegan(toque, evento);

  if (!f->dedo1 && !f->gesto) {
   f->dedo1 = toque;
   f->inicio = p;
   if (f->borrar) {
    f->historial.emplace_back();
    borrarEn(enElNivel(p));
    return true;
   }
   if (!f->vista) {
    f->vista = CCDrawNode::create();
    m_editorLayer->m_objectLayer->addChild(f->vista, 10000);
   }
   f->trazo = {enElNivel(p)};
   return true;
  }
  if (f->dedo1 && !f->dedo2) {
   f->dedo2 = toque;
   f->gesto = true;
   f->trazo.clear();
   if (f->vista) f->vista->clear();
   return true;
  }
  return false;
 }

 void ccTouchMoved(CCTouch* toque, CCEvent* evento) {
  auto f = m_fields.self();
  if (toque == f->dedoCopia) return;
  if (toque == f->dedoUI) return moverUI(toque->getLocation());
  if (!activo()) return EditorUI::ccTouchMoved(toque, evento);
  if (f->gesto) {
   if (f->dedo1 && f->dedo2) moverVista(toque);
   return;
  }
  if (toque != f->dedo1) return;
  if (f->borrar) return borrarEn(enElNivel(toque->getLocation()));
  if ((!f->dibujar && !f->difuminar) || f->trazo.empty()) return;

  if (f->dibujar && f->forma > 0) {
   f->trazo = figura(f->inicio, toque->getLocation());
  } else {
   CCPoint previo = f->trazo.back();
   float seguir = f->toque ? 1.f : 1.f - 0.8f * f->predic / 100.f;
   CCPoint nuevo = previo + (enElNivel(toque->getLocation()) - previo) * seguir;
   if (ccpDistance(previo, nuevo) < 0.5f) return;
   f->trazo.push_back(nuevo);
  }
  redibujarVista();
 }

 // Dos dedos: mover, zoom y rotar
 void moverVista(CCTouch* toque) {
  auto d1 = m_fields->dedo1;
  auto d2 = m_fields->dedo2;
  if (toque != d1 && toque != d2) return;
  auto otro = toque == d1 ? d2 : d1;
  CCPoint antes = toque->getPreviousLocation();
  CCPoint ahora = toque->getLocation();
  CCPoint fijo = otro->getLocation();
  float distAntes = ccpDistance(antes, fijo);
  float distAhora = ccpDistance(ahora, fijo);
  auto capa = m_editorLayer->m_objectLayer;
  CCPoint centro = capa->convertToNodeSpace((antes + fijo) * 0.5f);
  float giro = capa->getRotation();
  if (distAntes > 10.f) {
   this->updateZoom(std::clamp(capa->getScale() * std::pow(distAhora / distAntes, m_fields->sens), 0.1f, 4.f));
   if (m_fields->girarLienzo) {
    float delta = std::atan2(ahora.y - fijo.y, ahora.x - fijo.x)
     - std::atan2(antes.y - fijo.y, antes.x - fijo.x);
    while (delta > 3.14159f) delta -= 6.28318f;
    while (delta < -3.14159f) delta += 6.28318f;
    giro -= delta * 57.29578f * m_fields->sens;
   }
  }
  capa->setRotation(giro);
  capa->setPosition(capa->getPosition() + (ahora + fijo) * 0.5f - capa->convertToWorldSpace(centro));
  dibujarBarras();
 }

 void soltar(CCTouch* toque) {
  auto f = m_fields.self();
  if (toque == f->dedo1) f->dedo1 = nullptr;
  else if (toque == f->dedo2) f->dedo2 = nullptr;
  if (!f->dedo1 && !f->dedo2) {
   if (!f->historial.empty() && f->historial.back().creados.empty() && f->historial.back().quitados.empty()) {
    f->historial.pop_back();
   }
   reiniciar();
  }
 }

 void ccTouchEnded(CCTouch* toque, CCEvent* evento) {
  auto f = m_fields.self();
  if (toque == f->dedoCopia) { f->dedoCopia = nullptr; return; }
  if (toque == f->dedoUI) return soltarUI();
  if (!activo()) return EditorUI::ccTouchEnded(toque, evento);
  if (!f->gesto && toque == f->dedo1) {
   if (f->dibujar) {
    f->fin2 = toque->getLocation();
    if (f->forma > 0) f->trazo = figura(f->inicio, toque->getLocation());
    else f->trazo.push_back(enElNivel(toque->getLocation()));
    terminarTrazo();
   } else if (f->difuminar) {
    f->trazo.push_back(enElNivel(toque->getLocation()));
    difuminarTrazo();
   } else if (f->balde) {
    rellenar(enElNivel(toque->getLocation()));
   }
  }
  soltar(toque);
 }

 void ccTouchCancelled(CCTouch* toque, CCEvent* evento) {
  auto f = m_fields.self();
  if (toque == f->dedoCopia) { f->dedoCopia = nullptr; return; }
  if (toque == f->dedoUI) return soltarUI();
  if (!activo()) return EditorUI::ccTouchCancelled(toque, evento);
  soltar(toque);
 }
};

class $modify(MiNivel, LevelEditorLayer) {
 void updateVisibility(float dt) {
  LevelEditorLayer::updateVisibility(dt);
  if (m_editorUI) static_cast<MiEditor*>(m_editorUI)->aplicarVista();
 }
 // Inmortal al probar en el editor
 void playerTookDamage(PlayerObject* jugador) {
  if (m_editorUI && static_cast<MiEditor*>(m_editorUI)->esInmortal()) return;
  LevelEditorLayer::playerTookDamage(jugador);
 }
};

// Toque instantaneo tambien al jugar niveles
class $modify(MiJuego, PlayLayer) {
 void setupHasCompleted() {
  PlayLayer::setupHasCompleted();
  if (Mod::get()->getSavedValue<bool>("toque", false)) m_clickBetweenSteps = true;
 }
};
// FIN DEL ARCHIVO
