#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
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
 ENLAZAR, IMAN, FX_ARCO, FX_OSCURO, FX_CONTRASTE, FX_SEPIA, FX_DEGRADE, GRUPO,
 PESTANA = 200, FAMILIA = 250, PARAM = 300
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
 CCDrawNode* caja;
 CCLabelBMFont* label;
 int pestana;
 int accion;
};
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
  bool iman = false, grupo = false;
  int gradSucio = 0;
  unsigned int cantidad = 0;
  std::unordered_set<GameObject*> vistos;
  std::unordered_set<int> canalesTrig;
  std::map<std::string, int> trigs;
  std::vector<std::pair<int, int>> grads;
  CCNode* fotos = nullptr;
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
  f->estado = texto3(0.33f);
  f->textoBarras = texto3(0.25f);
  f->textoSlider = texto3(0.32f);

  for (int a : {MENU, DIBUJAR, BORRAR, BALDE, DIFUMINAR, DESHACER, REHACER, APAGAR}) crear(-1, a);
  for (int a : {CASILLA1, CASILLA2, CASILLA3, CASILLA4}) crear(-3, a);
  crear(-4, IMAN);
  crear(-4, GRUPO);
  for (int i = 0; i < 17; i++) crear(-2, PESTANA + i);
  auto grupo = [this](int p, std::initializer_list<int> lista) { for (int a : lista) crear(p, a); };
  auto P = [](int p) { return PARAM + p; };
  grupo(0, {TIPO, P(P_TAM), P(P_OPAC), P(P_SEPAR), P(P_SEPAZAR), P(P_DISP), P(P_PREDIC), P(P_OBJS), PREVIA, ENLAZAR});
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
   FX_ARCO, FX_OSCURO, FX_CONTRASTE, FX_SEPIA, FX_DEGRADE, ENLAZAR,
   P(P_FUERZA), P(P_LUZ), P(P_CALIDAD), UNIR_AUTO, UNIR_ULTIMO, UNIR_CAPA, SEPARAR,
   BALDE, REL_TRI, MOLD_EMPUJAR, MOLD_INFLAR, MOLD_PINCHAR, MOLD_REMOLINO, PARALAX, GRAD_A, GRAD_B});
  grupo(15, {BALDE, RELLENO, REL_TRI, TRIANGULO, LIBRE, COLOR, P(P_TAM), P(P_SOLAPE)});
  grupo(16, {MOLD_EMPUJAR, MOLD_INFLAR, MOLD_PINCHAR, MOLD_REMOLINO, P(P_TAM), P(P_FUERZA)});
  grupo(13, {DIFUMINAR, DIF_MODO, DIF_SUAVIZAR, DIF_DESENFOCAR, P(P_FUERZA), P(P_TAM), P(P_CALIDAD), P(P_MAXOBJ)});
  grupo(14, {TEMA, COL_ACENTO, COL_PANEL, COL_TEXTO, P(P_REDONDO), P(P_TEXTO), P(P_TRANSP), SONIDO, P(P_VOL), P(P_TONOSON),
   SON_EVENTO, SON_ARCHIVO, SON_PROBAR});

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
  auto caja = CCDrawNode::create();
  nodo->addChild(caja);
  auto label = CCLabelBMFont::create("-", "bigFont.fnt");
  label->setPosition({32.f, 13.f});
  nodo->addChild(label, 1);
  auto item = CCMenuItemSpriteExtra::create(nodo, this, menu_selector(MiEditor::alBoton));
  item->setTag(accion);
  m_fields->menu->addChild(item);
  m_fields->botones.push_back({item, caja, label, pestana, accion});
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
  static const char* tabs[] = {"Pincel", "Brochas", "Formas", "Color", "Textura", "Trazo", "Capas", "Anim", "Optim", "3D", "Galeria", "Vista", "FX", "Difumina", "Estilo", "Rellenar", "Moldear"};
  static const char* tipos[] = {"Normal", "Difuso", "Glow"};
  static const char* sonidos[] = {"Mudo", "Son Suave", "Son Arcade", "Son Cofre", "Son Magia", "Son Retro", "Son Propio"};
  static const char* temas[] = {"Amarillo", "Cian", "Rosa", "Verde", "Blanco", "Naranja", "Violeta", "Rojo", "Propio"};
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
    static const char* modos[] = {"Mezclar", "Empujar", "Inflar", "Pinchar", "Remolino", "Glow", "Enlazar"};
    return modos[f->modoDif % 7];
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
   case ENLAZAR: return "Enlazar";
   case IMAN: return siNo("Iman", f->iman);
   case GRUPO: return siNo("Grupo", f->grupo);
   case FX_ARCO: return "Arcoiris";
   case FX_OSCURO: return "Oscurecer";
   case FX_CONTRASTE: return "Contraste";
   case FX_SEPIA: return "Sepia";
   case FX_DEGRADE: return "Degrade 1-2";
   default: return "";
  }
 }

 bool encendido(int a) {
  auto f = m_fields.self();
  if (a >= PARAM) return f->param == a - PARAM;
  if (a >= FAMILIA) return f->familia == a - FAMILIA;
  if (a >= PESTANA) return f->pestana == a - PESTANA;
  if (a >= LIBRE && a <= DEGRADADO) return f->forma == a - LIBRE;
  switch (a) {
   case DIBUJAR: return f->dibujar;
   case DIFUMINAR: return f->difuminar;
   case ENLAZAR: return f->difuminar && f->modoDif == 6;
   case IMAN: return f->iman;
   case GRUPO: return f->grupo;
   case UNIR_AUTO: return f->unirAuto;
   case BORRAR: return f->borrar;
   case BALDE: return f->balde;
   case COPIAR: return f->copiando;
   case PREVIA: return f->previa;
   case RELLENO: return f->relleno;
   case REL_TRI: return f->relTri;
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
 void actualizar() {
  auto f = m_fields.self();
  auto win = CCDirector::get()->getWinSize();
  bool h = f->horizontal;
  float e = f->escala * (h ? 1.f : 0.85f);
  bool girado = !h && f->textoGirado;
  auto c = ccc4FFromccc3B(acentoTema());
  auto pc = ccc4FFromccc3B(f->panelColor);
  ccColor4F fondoBoton = {pc.r * 1.6f + 0.03f, pc.g * 1.6f + 0.03f, pc.b * 1.6f + 0.03f, f->transp};
  float x0 = win.width, y0 = win.height, x1 = 0, y1 = 0;
  int n = 0, t = 0, q = 0, total = 0, pestanas = 0;
  for (auto& b : f->botones) {
   if (b.pestana == f->pestana) total++;
   if (b.pestana == -2) pestanas++;
  }
  int filas = (total + 5) / 6;
  int porCol = girado ? 4 : 8;
  int colsTab = (pestanas + porCol - 1) / porCol;
  float escalaArriba = std::min(f->escala, (win.width - 10) / (8 * 66.f));
  for (auto& b : f->botones) {
   bool tab = b.pestana == -2;
   bool on = encendido(b.accion);
   b.label->setString(texto(b.accion).c_str());
   b.label->limitLabelWidth(56.f, 0.36f * f->letra, 0.1f);
   b.label->setColor(on ? ccColor3B{10, 10, 10} : (tab ? acentoTema() : f->textoColor));
   b.caja->clear();
   ccColor4F borde = {c.r, c.g, c.b, tab ? 0.9f : 0.25f};
   cajita(b.caja, {1, 1}, {63, 23}, on ? c : fondoBoton, borde);
   if (b.pestana == -1) {
    b.item->setScale(escalaArriba);
    b.item->m_baseScale = escalaArriba;
    b.item->setPosition({win.width / 2 + (q++ - 3.5f) * 66.f * escalaArriba, win.height - 15});
    continue;
   }
   if (b.pestana == -3) {
    int i = b.accion - CASILLA1;
    bool ver3 = f->abierto || activo();
    b.item->setVisible(ver3);
    b.item->setEnabled(ver3);
    b.item->setScale(0.8f);
    b.item->m_baseScale = 0.8f;
    CCPoint pc3 = {h ? win.width - 172.f : 172.f, win.height / 2 + (1.5f - i) * 30.f - 10.f};
    b.item->setPosition(pc3);
    b.label->limitLabelWidth(56.f, 0.6f, 0.1f);
    continue;
   }
   if (b.pestana == -4) {
    b.item->setScale(0.85f);
    b.item->m_baseScale = 0.85f;
    b.item->setPosition({h ? win.width - 45.f : 45.f, win.height - (b.accion == GRUPO ? 86.f : 62.f)});
    continue;
   }
   b.item->setScale(e);
   b.item->m_baseScale = e;
   b.item->setRotation(girado ? -90.f : 0.f);
   bool ver = f->abierto && (tab || b.pestana == f->pestana);
   b.item->setVisible(ver);
   b.item->setEnabled(ver);
   if (!ver) continue;
   int i = tab ? t++ : n++;
   CCPoint p;
   float sep = f->espacio;
   if (h) {
    int porFila = (pestanas + 1) / 2;
    p = tab
     ? CCPoint{win.width / 2 + (i % porFila - (porFila - 1) / 2.f) * 66.f * e * sep, 16.f + (1 - i / porFila) * 26.f * e * sep}
     : CCPoint{win.width / 2 + (i % 6 - 2.5f) * 66.f * e * sep, 22.f + (2 + filas - 1 - i / 6) * 26.f * e * sep};
   } else {
    float ancho = (girado ? 26.f : 66.f) * e * sep;
    float alto = (girado ? 66.f : 26.f) * e * sep;
    int col = tab ? i / porCol : colsTab + i / porCol;
    float desdeBorde = 4.f + ancho * (col + 0.5f) + (tab ? 0.f : 6.f);
    p = CCPoint{f->ladoIzq ? 165.f + desdeBorde : win.width - desdeBorde, win.height - 46 - alto * (i % porCol + 0.5f)};
   }
   p = CCPoint{p.x + f->dx, p.y + f->dy};
   b.item->setPosition(p);
   float mx = (girado ? 13.f : 33.f) * e, my = (girado ? 33.f : 13.f) * e;
   x0 = std::min(x0, p.x - mx);
   x1 = std::max(x1, p.x + mx);
   y0 = std::min(y0, p.y - my);
   y1 = std::max(y1, p.y + my);
  }
  f->panel->clear();
  f->panelA = CCPoint{x0, y0};
  f->panelB = CCPoint{x1, y1};
  if (f->abierto) {
   f->panelA = CCPoint{x0 - 7, y0 - 7};
   f->panelB = CCPoint{x1 + 7, y1 + 15};
   cajita(f->panel, f->panelA, f->panelB, {pc.r, pc.g, pc.b, f->transp * 0.95f}, c);
   // Agarradera para arrastrar el panel
   float medio = (x0 + x1) / 2;
   f->panel->drawSegment({medio - 18, y1 + 8}, {medio + 18, y1 + 8}, 2.5f, c);
  }

  std::string modo = f->dibujar ? "DIBUJANDO" : f->borrar ? "BORRANDO" : f->balde ? "BALDE" : f->difuminar ? (f->modoDif >= 1 && f->modoDif <= 4 ? "MOLDEANDO" : f->modoDif == 6 ? "ENLAZANDO" : "DIFUMINANDO") : "";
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
  bool lados = activo() || f->abierto;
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
  if (activo() || f->abierto) {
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
  if (f->abierto || activo()) {
   for (auto& b : f->botones) {
    if (b.pestana != -3) continue;
    int id = f->casillas[b.accion - CASILLA1];
    if (id > 0) foto(id, b.item->getPosition(), 0.5f, 0.5f, 0.f, {255, 255, 255}, 1.f);
   }
  }
  bool galeria = f->pestana == 10;
  if (!f->abierto || (!galeria && !f->previa)) return;
  auto win = CCDirector::get()->getWinSize();
  float cx = win.width / 2 - (f->horizontal ? 0.f : 40.f);
  float cy = win.height - 112;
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
  struct Pieza { int id; float x, y, ex, ey, giro, h, s, v; };
  std::vector<Pieza> piezas;
  std::stringstream ss(datos);
  std::string objeto;
  while (std::getline(ss, objeto, ';')) {
   std::stringstream so(objeto);
   std::string k, v;
   Pieza p = {0, 0, 0, 1, 1, 0, 0, 0, 1};
   while (std::getline(so, k, ',') && std::getline(so, v, ',')) {
    float n = std::strtof(v.c_str(), nullptr);
    if (k == "1") p.id = static_cast<int>(n);
    else if (k == "2") p.x = n;
    else if (k == "3") p.y = n;
    else if (k == "6") p.giro = n;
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
  if (piezas.empty()) return;
  float x0 = piezas[0].x, x1 = x0, y0 = piezas[0].y, y1 = y0;
  for (auto& p : piezas) {
   x0 = std::min(x0, p.x - 15 * std::abs(p.ex)); x1 = std::max(x1, p.x + 15 * std::abs(p.ex));
   y0 = std::min(y0, p.y - 15 * std::abs(p.ey)); y1 = std::max(y1, p.y + 15 * std::abs(p.ey));
  }
  float k = std::min({1.f, 190.f / std::max(1.f, x1 - x0), 70.f / std::max(1.f, y1 - y0)});
  size_t salto = piezas.size() / 500 + 1;
  for (size_t i = 0; i < piezas.size(); i += salto) {
   auto& p = piezas[i];
   CCPoint pos = {centro.x + (p.x - (x0 + x1) / 2) * k, centro.y + (p.y - (y0 + y1) / 2) * k};
   foto(p.id, pos, p.ex * k, p.ey * k, p.giro, hsvARGB(p.h, p.s, p.v), 1.f);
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
    m_fields->gradSucio = 15;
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
  if (a >= PARAM) f->param = a - PARAM;
  else if (a >= FAMILIA) { f->familia = a - FAMILIA; usarPincel(); }
  else if (a >= PESTANA) { f->pestana = a - PESTANA; evento = 1; }
  else if (a >= LIBRE && a <= DEGRADADO) f->forma = a - LIBRE;
  else switch (a) {
   case MENU: f->abierto = !f->abierto; evento = 2; break;
   case DIBUJAR: cambiarModo(!f->dibujar, false, false); evento = 2; break;
   case DIFUMINAR:
    if (f->modoDif == 6) f->modoDif = 0;
    cambiarModo(false, false, false, !f->difuminar); evento = 2; break;
   case ENLAZAR: {
    bool prender = !(f->difuminar && f->modoDif == 6);
    f->modoDif = 6;
    cambiarModo(false, false, false, prender);
    evento = 2;
    break;
   }
   case GRUPO:
    f->grupo = !f->grupo;
    aviso(f->grupo ? "Selecciona un trigger y toca un objeto" : "Grupo apagado");
    evento = 2;
    break;
   case IMAN:
    f->iman = !f->iman;
    aviso(f->iman ? "Iman activado" : "Iman apagado");
    evento = 2;
    break;
   case REHACER: rehacer(); evento = 4; break;
   case UNIR_AUTO: f->unirAuto = !f->unirAuto; break;
   case UNIR_ULTIMO: unirUltimo(); evento = 7; break;
   case UNIR_CAPA: unirLista(objetivos(), true); evento = 7; break;
   case SEPARAR: unirLista(objetivos(), false); evento = 7; break;
   case FX_SOMBRA: case FX_BORDE: case FX_NEON: fxCopias(a); evento = 7; break;
   case FX_GRIS: case FX_INVERTIR: case FX_TONO: case FX_LUZ: case FX_RUIDO:
   case FX_PIXEL: case FX_ESPEJOH: case FX_ESPEJOV: case FX_TEMBLOR:
   case FX_ARCO: case FX_OSCURO: case FX_CONTRASTE: case FX_SEPIA: case FX_DEGRADE: fxCambio(a); evento = 7; break;
   case DIF_MODO: f->modoDif = (f->modoDif + 1) % 7; break;
   case MOLD_EMPUJAR: case MOLD_INFLAR: case MOLD_PINCHAR: case MOLD_REMOLINO: {
    int modo = a - MOLD_EMPUJAR + 1;
    bool prender = !(f->difuminar && f->modoDif == modo);
    f->modoDif = modo;
    cambiarModo(false, false, false, prender);
    evento = 2;
    break;
   }
   case PARALAX: crearParalax(); evento = 7; break;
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
  // Lo que crean los botones del mod no lo enlaza el iman
  marcarVistos();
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
  f->grupo = f->iman = f->copiando = f->play = f->animar = f->fondoElegido = f->abierto = false;
  f->casilla = -1;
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
  // El degradado se redibuja varios cuadros para que tome el color nuevo
  if (m_fields->gradSucio > 0) {
   m_fields->gradSucio--;
   m_editorLayer->updateGradientLayers();
  }
  revisarNuevos();
  if (m_fields->play) m_fields->tiempo += dt;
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
  if (f->forma == 0) predecir();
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
  if (id > 890) id = 600;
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
  auto f = m_fields.self();
  std::vector<GameObject*> lista;
  if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  if (lista.empty()) lista = deCapa(f->capa);
  lista.erase(std::remove_if(lista.begin(), lista.end(), [](GameObject* o) {
   return o->m_objectID == 899 || o->m_objectID == 901 || o->m_objectID == 2903;
  }), lista.end());
  if (!revisarCantidad(lista)) return;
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
  // Fuerza: cuanto acompana a la camara (mas alto = se ve mas lejos)
  crearTexto(fmt::format("1,901,2,15,3,{},10,999,51,{},141,1,143,{:.2f};", 465 + f->capa * 30, grupo, f->fuerza / 100.f));
  aviso(fmt::format("Paralax: {} objetos en el grupo {}", hechos, grupo));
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

 // ================= Iman y enlazar =================
 bool enlazable(GameObject* o) {
  return o->m_objectID != 899 && o->m_objectID != 901 && o->m_objectID != 2903;
 }

 void marcarVistos() {
  auto f = m_fields.self();
  f->vistos.clear();
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) f->vistos.insert(obj);
  f->cantidad = m_editorLayer->m_objects->count();
 }

 // Une los objetos junto con todo lo que ya tenian enlazado
 void enlazar(std::vector<GameObject*> const& lista) {
  std::unordered_set<GameObject*> juntos(lista.begin(), lista.end());
  std::unordered_set<int> links;
  for (auto obj : lista) if (obj->m_linkedGroup > 0) links.insert(obj->m_linkedGroup);
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (links.count(obj->m_linkedGroup)) juntos.insert(obj);
  }
  if (juntos.size() < 2) return;
  unirLista({juntos.begin(), juntos.end()}, true);
 }

 bool cerca(GameObject* a, GameObject* b) {
  float x = std::abs(a->getPosition().x - b->getPosition().x) - 15.f * (std::abs(a->getScaleX()) + std::abs(b->getScaleX()));
  float y = std::abs(a->getPosition().y - b->getPosition().y) - 15.f * (std::abs(a->getScaleY()) + std::abs(b->getScaleY()));
  return x <= 3.f && y <= 3.f;
 }

 void imanar(std::vector<GameObject*> const& puestos) {
  if (puestos.empty() || puestos.size() > 100) return;
  for (auto nuevo : puestos) {
   if (!enlazable(nuevo)) continue;
   std::vector<GameObject*> junto = {nuevo};
   for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
    if (obj != nuevo && obj->m_editorLayer == nuevo->m_editorLayer && enlazable(obj) && cerca(nuevo, obj)) junto.push_back(obj);
   }
   if (junto.size() > 1) enlazar(junto);
  }
 }

 void revisarNuevos() {
  auto f = m_fields.self();
  if (!f->iman || m_editorLayer->m_objects->count() == f->cantidad) return;
  std::vector<GameObject*> puestos;
  if (!activo()) {
   for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
    if (!f->vistos.count(obj)) puestos.push_back(obj);
   }
  }
  marcarVistos();
  imanar(puestos);
 }

 // Tambien enlaza lo que se arrastra hasta quedar pegado a otro
 void imanarSeleccion() {
  if (!m_fields->iman) return;
  std::vector<GameObject*> lista;
  if (m_selectedObject) lista.push_back(m_selectedObject);
  else if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  imanar(lista);
 }

 // ================= Grupo entre trigger y objeto =================
 bool usaGrupo(int id) {
  static const std::unordered_set<int> ids = {901, 1006, 1007, 1049, 1268, 1346, 1347, 1585, 1616, 1814,
   1815, 2067, 3006, 3007, 3008, 3009, 3010, 3016};
  return ids.count(id) > 0;
 }

 std::string leerClave(std::string const& datos, std::string const& clave) {
  std::stringstream ss(datos);
  std::string k, v;
  while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) if (k == clave) return v;
  return "";
 }

 std::string ponerClave(std::string const& datos, std::string const& clave, std::string const& valorNuevo) {
  std::stringstream ss(datos);
  std::string k, v, res;
  bool estaba = false;
  while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) {
   if (k == clave) { v = valorNuevo; estaba = true; }
   if (!res.empty()) res += ",";
   res += k + "," + v;
  }
  if (!estaba) res += "," + clave + "," + valorNuevo;
  return res;
 }

 // Vuelve a crear el objeto con los datos nuevos y lo anota para deshacer
 GameObject* cambiarDatos(GameObject* obj, std::string const& datos, Paso& paso) {
  std::string antes = obj->getSaveString(m_editorLayer);
  auto nuevos = m_editorLayer->createObjectsFromString(datos + ";", true, true);
  if (!nuevos || nuevos->count() == 0) return nullptr;
  auto nuevo = static_cast<GameObject*>(nuevos->objectAtIndex(0));
  reponerCanal(nuevo);
  paso.quitados.push_back({antes, Ref<GameObject>(obj)});
  paso.creados.push_back(nuevo);
  cambiarReferencia(obj, nuevo);
  m_editorLayer->removeObject(obj, true);
  return nuevo;
 }

 GameObject* objetoEn(CCPoint p, GameObject* menos) {
  GameObject* elegido = nullptr;
  float mejor = 100000.f;
  int capa = m_editorLayer->m_currentLayer;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (obj == menos || (capa != -1 && obj->m_editorLayer != capa)) continue;
   CCPoint d = obj->getPosition() - p;
   if (std::abs(d.x) > 15.f * std::abs(obj->getScaleX()) + 3.f) continue;
   if (std::abs(d.y) > 15.f * std::abs(obj->getScaleY()) + 3.f) continue;
   float dist = ccpDistance(obj->getPosition(), p);
   if (dist < mejor) { mejor = dist; elegido = obj; }
  }
  return elegido;
 }

 void unirGrupo(GameObject* trigger, GameObject* obj) {
  std::string dt = trigger->getSaveString(m_editorLayer);
  std::string dobj = obj->getSaveString(m_editorLayer);
  int destino = std::atoi(leerClave(dt, "51").c_str());
  std::string grupos = leerClave(dobj, "57");
  if (destino > 0 && ("." + grupos + ".").find(fmt::format(".{}.", destino)) != std::string::npos) {
   return aviso(fmt::format("Ya comparten el grupo {}", destino));
  }
  if (destino > 0 && !grupos.empty()) return aviso("Los dos ya tienen grupo: no cambie nada");
  int g = destino;
  if (g <= 0 && !grupos.empty()) g = std::atoi(grupos.c_str());
  if (g <= 0) {
   std::unordered_set<int> usados;
   g = m_editorLayer->getNextFreeGroupID(usados);
  }
  this->deselectAll();
  auto& paso = nuevoPaso();
  if (grupos.empty()) cambiarDatos(obj, ponerClave(dobj, "57", fmt::format("{}", g)), paso);
  GameObject* quedo = trigger;
  if (destino <= 0) {
   auto texto = ponerClave(dt, "51", fmt::format("{}", g));
   // Pulse: ademas hay que decirle que apunta a un grupo
   if (trigger->m_objectID == 1006) texto = ponerClave(texto, "52", "1");
   if (auto nuevo = cambiarDatos(trigger, texto, paso)) quedo = nuevo;
  }
  // El trigger queda seleccionado para seguir tocando objetos
  this->selectObject(quedo, true);
  this->updateButtons();
  aviso(fmt::format("Grupo {}", g));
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
  auto copia = [&](GameObject* obj, float dx, float dy, float e#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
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
 ENLAZAR, IMAN, FX_ARCO, FX_OSCURO, FX_CONTRASTE, FX_SEPIA, FX_DEGRADE, GRUPO,
 PESTANA = 200, FAMILIA = 250, PARAM = 300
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
 CCDrawNode* caja;
 CCLabelBMFont* label;
 int pestana;
 int accion;
};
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
  bool iman = false, grupo = false;
  int gradSucio = 0;
  unsigned int cantidad = 0;
  std::unordered_set<GameObject*> vistos;
  std::unordered_set<int> canalesTrig;
  std::map<std::string, int> trigs;
  std::vector<std::pair<int, int>> grads;
  CCNode* fotos = nullptr;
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
  f->estado = texto3(0.33f);
  f->textoBarras = texto3(0.25f);
  f->textoSlider = texto3(0.32f);

  for (int a : {MENU, DIBUJAR, BORRAR, BALDE, DIFUMINAR, DESHACER, REHACER, APAGAR}) crear(-1, a);
  for (int a : {CASILLA1, CASILLA2, CASILLA3, CASILLA4}) crear(-3, a);
  crear(-4, IMAN);
  crear(-4, GRUPO);
  for (int i = 0; i < 17; i++) crear(-2, PESTANA + i);
  auto grupo = [this](int p, std::initializer_list<int> lista) { for (int a : lista) crear(p, a); };
  auto P = [](int p) { return PARAM + p; };
  grupo(0, {TIPO, P(P_TAM), P(P_OPAC), P(P_SEPAR), P(P_SEPAZAR), P(P_DISP), P(P_PREDIC), P(P_OBJS), PREVIA, ENLAZAR});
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
   FX_ARCO, FX_OSCURO, FX_CONTRASTE, FX_SEPIA, FX_DEGRADE, ENLAZAR,
   P(P_FUERZA), P(P_LUZ), P(P_CALIDAD), UNIR_AUTO, UNIR_ULTIMO, UNIR_CAPA, SEPARAR,
   BALDE, REL_TRI, MOLD_EMPUJAR, MOLD_INFLAR, MOLD_PINCHAR, MOLD_REMOLINO, PARALAX, GRAD_A, GRAD_B});
  grupo(15, {BALDE, RELLENO, REL_TRI, TRIANGULO, LIBRE, COLOR, P(P_TAM), P(P_SOLAPE)});
  grupo(16, {MOLD_EMPUJAR, MOLD_INFLAR, MOLD_PINCHAR, MOLD_REMOLINO, P(P_TAM), P(P_FUERZA)});
  grupo(13, {DIFUMINAR, DIF_MODO, DIF_SUAVIZAR, DIF_DESENFOCAR, P(P_FUERZA), P(P_TAM), P(P_CALIDAD), P(P_MAXOBJ)});
  grupo(14, {TEMA, COL_ACENTO, COL_PANEL, COL_TEXTO, P(P_REDONDO), P(P_TEXTO), P(P_TRANSP), SONIDO, P(P_VOL), P(P_TONOSON),
   SON_EVENTO, SON_ARCHIVO, SON_PROBAR});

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
  auto caja = CCDrawNode::create();
  nodo->addChild(caja);
  auto label = CCLabelBMFont::create("-", "bigFont.fnt");
  label->setPosition({32.f, 13.f});
  nodo->addChild(label, 1);
  auto item = CCMenuItemSpriteExtra::create(nodo, this, menu_selector(MiEditor::alBoton));
  item->setTag(accion);
  m_fields->menu->addChild(item);
  m_fields->botones.push_back({item, caja, label, pestana, accion});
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
  static const char* tabs[] = {"Pincel", "Brochas", "Formas", "Color", "Textura", "Trazo", "Capas", "Anim", "Optim", "3D", "Galeria", "Vista", "FX", "Difumina", "Estilo", "Rellenar", "Moldear"};
  static const char* tipos[] = {"Normal", "Difuso", "Glow"};
  static const char* sonidos[] = {"Mudo", "Son Suave", "Son Arcade", "Son Cofre", "Son Magia", "Son Retro", "Son Propio"};
  static const char* temas[] = {"Amarillo", "Cian", "Rosa", "Verde", "Blanco", "Naranja", "Violeta", "Rojo", "Propio"};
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
    static const char* modos[] = {"Mezclar", "Empujar", "Inflar", "Pinchar", "Remolino", "Glow", "Enlazar"};
    return modos[f->modoDif % 7];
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
   case ENLAZAR: return "Enlazar";
   case IMAN: return siNo("Iman", f->iman);
   case GRUPO: return siNo("Grupo", f->grupo);
   case FX_ARCO: return "Arcoiris";
   case FX_OSCURO: return "Oscurecer";
   case FX_CONTRASTE: return "Contraste";
   case FX_SEPIA: return "Sepia";
   case FX_DEGRADE: return "Degrade 1-2";
   default: return "";
  }
 }

 bool encendido(int a) {
  auto f = m_fields.self();
  if (a >= PARAM) return f->param == a - PARAM;
  if (a >= FAMILIA) return f->familia == a - FAMILIA;
  if (a >= PESTANA) return f->pestana == a - PESTANA;
  if (a >= LIBRE && a <= DEGRADADO) return f->forma == a - LIBRE;
  switch (a) {
   case DIBUJAR: return f->dibujar;
   case DIFUMINAR: return f->difuminar;
   case ENLAZAR: return f->difuminar && f->modoDif == 6;
   case IMAN: return f->iman;
   case GRUPO: return f->grupo;
   case UNIR_AUTO: return f->unirAuto;
   case BORRAR: return f->borrar;
   case BALDE: return f->balde;
   case COPIAR: return f->copiando;
   case PREVIA: return f->previa;
   case RELLENO: return f->relleno;
   case REL_TRI: return f->relTri;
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
 void actualizar() {
  auto f = m_fields.self();
  auto win = CCDirector::get()->getWinSize();
  bool h = f->horizontal;
  float e = f->escala * (h ? 1.f : 0.85f);
  bool girado = !h && f->textoGirado;
  auto c = ccc4FFromccc3B(acentoTema());
  auto pc = ccc4FFromccc3B(f->panelColor);
  ccColor4F fondoBoton = {pc.r * 1.6f + 0.03f, pc.g * 1.6f + 0.03f, pc.b * 1.6f + 0.03f, f->transp};
  float x0 = win.width, y0 = win.height, x1 = 0, y1 = 0;
  int n = 0, t = 0, q = 0, total = 0, pestanas = 0;
  for (auto& b : f->botones) {
   if (b.pestana == f->pestana) total++;
   if (b.pestana == -2) pestanas++;
  }
  int filas = (total + 5) / 6;
  int porCol = girado ? 4 : 8;
  int colsTab = (pestanas + porCol - 1) / porCol;
  float escalaArriba = std::min(f->escala, (win.width - 10) / (8 * 66.f));
  for (auto& b : f->botones) {
   bool tab = b.pestana == -2;
   bool on = encendido(b.accion);
   b.label->setString(texto(b.accion).c_str());
   b.label->limitLabelWidth(56.f, 0.36f * f->letra, 0.1f);
   b.label->setColor(on ? ccColor3B{10, 10, 10} : (tab ? acentoTema() : f->textoColor));
   b.caja->clear();
   ccColor4F borde = {c.r, c.g, c.b, tab ? 0.9f : 0.25f};
   cajita(b.caja, {1, 1}, {63, 23}, on ? c : fondoBoton, borde);
   if (b.pestana == -1) {
    b.item->setScale(escalaArriba);
    b.item->m_baseScale = escalaArriba;
    b.item->setPosition({win.width / 2 + (q++ - 3.5f) * 66.f * escalaArriba, win.height - 15});
    continue;
   }
   if (b.pestana == -3) {
    int i = b.accion - CASILLA1;
    bool ver3 = f->abierto || activo();
    b.item->setVisible(ver3);
    b.item->setEnabled(ver3);
    b.item->setScale(0.8f);
    b.item->m_baseScale = 0.8f;
    CCPoint pc3 = {h ? win.width - 172.f : 172.f, win.height / 2 + (1.5f - i) * 30.f - 10.f};
    b.item->setPosition(pc3);
    b.label->limitLabelWidth(56.f, 0.6f, 0.1f);
    continue;
   }
   if (b.pestana == -4) {
    b.item->setScale(0.85f);
    b.item->m_baseScale = 0.85f;
    b.item->setPosition({h ? win.width - 45.f : 45.f, win.height - (b.accion == GRUPO ? 86.f : 62.f)});
    continue;
   }
   b.item->setScale(e);
   b.item->m_baseScale = e;
   b.item->setRotation(girado ? -90.f : 0.f);
   bool ver = f->abierto && (tab || b.pestana == f->pestana);
   b.item->setVisible(ver);
   b.item->setEnabled(ver);
   if (!ver) continue;
   int i = tab ? t++ : n++;
   CCPoint p;
   float sep = f->espacio;
   if (h) {
    int porFila = (pestanas + 1) / 2;
    p = tab
     ? CCPoint{win.width / 2 + (i % porFila - (porFila - 1) / 2.f) * 66.f * e * sep, 16.f + (1 - i / porFila) * 26.f * e * sep}
     : CCPoint{win.width / 2 + (i % 6 - 2.5f) * 66.f * e * sep, 22.f + (2 + filas - 1 - i / 6) * 26.f * e * sep};
   } else {
    float ancho = (girado ? 26.f : 66.f) * e * sep;
    float alto = (girado ? 66.f : 26.f) * e * sep;
    int col = tab ? i / porCol : colsTab + i / porCol;
    float desdeBorde = 4.f + ancho * (col + 0.5f) + (tab ? 0.f : 6.f);
    p = CCPoint{f->ladoIzq ? 165.f + desdeBorde : win.width - desdeBorde, win.height - 46 - alto * (i % porCol + 0.5f)};
   }
   p = CCPoint{p.x + f->dx, p.y + f->dy};
   b.item->setPosition(p);
   float mx = (girado ? 13.f : 33.f) * e, my = (girado ? 33.f : 13.f) * e;
   x0 = std::min(x0, p.x - mx);
   x1 = std::max(x1, p.x + mx);
   y0 = std::min(y0, p.y - my);
   y1 = std::max(y1, p.y + my);
  }
  f->panel->clear();
  f->panelA = CCPoint{x0, y0};
  f->panelB = CCPoint{x1, y1};
  if (f->abierto) {
   f->panelA = CCPoint{x0 - 7, y0 - 7};
   f->panelB = CCPoint{x1 + 7, y1 + 15};
   cajita(f->panel, f->panelA, f->panelB, {pc.r, pc.g, pc.b, f->transp * 0.95f}, c);
   // Agarradera para arrastrar el panel
   float medio = (x0 + x1) / 2;
   f->panel->drawSegment({medio - 18, y1 + 8}, {medio + 18, y1 + 8}, 2.5f, c);
  }

  std::string modo = f->dibujar ? "DIBUJANDO" : f->borrar ? "BORRANDO" : f->balde ? "BALDE" : f->difuminar ? (f->modoDif >= 1 && f->modoDif <= 4 ? "MOLDEANDO" : f->modoDif == 6 ? "ENLAZANDO" : "DIFUMINANDO") : "";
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
  bool lados = activo() || f->abierto;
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
  if (activo() || f->abierto) {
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
  if (f->abierto || activo()) {
   for (auto& b : f->botones) {
    if (b.pestana != -3) continue;
    int id = f->casillas[b.accion - CASILLA1];
    if (id > 0) foto(id, b.item->getPosition(), 0.5f, 0.5f, 0.f, {255, 255, 255}, 1.f);
   }
  }
  bool galeria = f->pestana == 10;
  if (!f->abierto || (!galeria && !f->previa)) return;
  auto win = CCDirector::get()->getWinSize();
  float cx = win.width / 2 - (f->horizontal ? 0.f : 40.f);
  float cy = win.height - 112;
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
  struct Pieza { int id; float x, y, ex, ey, giro, h, s, v; };
  std::vector<Pieza> piezas;
  std::stringstream ss(datos);
  std::string objeto;
  while (std::getline(ss, objeto, ';')) {
   std::stringstream so(objeto);
   std::string k, v;
   Pieza p = {0, 0, 0, 1, 1, 0, 0, 0, 1};
   while (std::getline(so, k, ',') && std::getline(so, v, ',')) {
    float n = std::strtof(v.c_str(), nullptr);
    if (k == "1") p.id = static_cast<int>(n);
    else if (k == "2") p.x = n;
    else if (k == "3") p.y = n;
    else if (k == "6") p.giro = n;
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
  if (piezas.empty()) return;
  float x0 = piezas[0].x, x1 = x0, y0 = piezas[0].y, y1 = y0;
  for (auto& p : piezas) {
   x0 = std::min(x0, p.x - 15 * std::abs(p.ex)); x1 = std::max(x1, p.x + 15 * std::abs(p.ex));
   y0 = std::min(y0, p.y - 15 * std::abs(p.ey)); y1 = std::max(y1, p.y + 15 * std::abs(p.ey));
  }
  float k = std::min({1.f, 190.f / std::max(1.f, x1 - x0), 70.f / std::max(1.f, y1 - y0)});
  size_t salto = piezas.size() / 500 + 1;
  for (size_t i = 0; i < piezas.size(); i += salto) {
   auto& p = piezas[i];
   CCPoint pos = {centro.x + (p.x - (x0 + x1) / 2) * k, centro.y + (p.y - (y0 + y1) / 2) * k};
   foto(p.id, pos, p.ex * k, p.ey * k, p.giro, hsvARGB(p.h, p.s, p.v), 1.f);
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
    m_fields->gradSucio = 15;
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
  if (a >= PARAM) f->param = a - PARAM;
  else if (a >= FAMILIA) { f->familia = a - FAMILIA; usarPincel(); }
  else if (a >= PESTANA) { f->pestana = a - PESTANA; evento = 1; }
  else if (a >= LIBRE && a <= DEGRADADO) f->forma = a - LIBRE;
  else switch (a) {
   case MENU: f->abierto = !f->abierto; evento = 2; break;
   case DIBUJAR: cambiarModo(!f->dibujar, false, false); evento = 2; break;
   case DIFUMINAR:
    if (f->modoDif == 6) f->modoDif = 0;
    cambiarModo(false, false, false, !f->difuminar); evento = 2; break;
   case ENLAZAR: {
    bool prender = !(f->difuminar && f->modoDif == 6);
    f->modoDif = 6;
    cambiarModo(false, false, false, prender);
    evento = 2;
    break;
   }
   case GRUPO:
    f->grupo = !f->grupo;
    aviso(f->grupo ? "Selecciona un trigger y toca un objeto" : "Grupo apagado");
    evento = 2;
    break;
   case IMAN:
    f->iman = !f->iman;
    aviso(f->iman ? "Iman activado" : "Iman apagado");
    evento = 2;
    break;
   case REHACER: rehacer(); evento = 4; break;
   case UNIR_AUTO: f->unirAuto = !f->unirAuto; break;
   case UNIR_ULTIMO: unirUltimo(); evento = 7; break;
   case UNIR_CAPA: unirLista(objetivos(), true); evento = 7; break;
   case SEPARAR: unirLista(objetivos(), false); evento = 7; break;
   case FX_SOMBRA: case FX_BORDE: case FX_NEON: fxCopias(a); evento = 7; break;
   case FX_GRIS: case FX_INVERTIR: case FX_TONO: case FX_LUZ: case FX_RUIDO:
   case FX_PIXEL: case FX_ESPEJOH: case FX_ESPEJOV: case FX_TEMBLOR:
   case FX_ARCO: case FX_OSCURO: case FX_CONTRASTE: case FX_SEPIA: case FX_DEGRADE: fxCambio(a); evento = 7; break;
   case DIF_MODO: f->modoDif = (f->modoDif + 1) % 7; break;
   case MOLD_EMPUJAR: case MOLD_INFLAR: case MOLD_PINCHAR: case MOLD_REMOLINO: {
    int modo = a - MOLD_EMPUJAR + 1;
    bool prender = !(f->difuminar && f->modoDif == modo);
    f->modoDif = modo;
    cambiarModo(false, false, false, prender);
    evento = 2;
    break;
   }
   case PARALAX: crearParalax(); evento = 7; break;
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
  // Lo que crean los botones del mod no lo enlaza el iman
  marcarVistos();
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
  f->grupo = f->iman = f->copiando = f->play = f->animar = f->fondoElegido = f->abierto = false;
  f->casilla = -1;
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
  // El degradado se redibuja varios cuadros para que tome el color nuevo
  if (m_fields->gradSucio > 0) {
   m_fields->gradSucio--;
   m_editorLayer->updateGradientLayers();
  }
  revisarNuevos();
  if (m_fields->play) m_fields->tiempo += dt;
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
  if (f->forma == 0) predecir();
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
  if (id > 890) id = 600;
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
  auto f = m_fields.self();
  std::vector<GameObject*> lista;
  if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  if (lista.empty()) lista = deCapa(f->capa);
  lista.erase(std::remove_if(lista.begin(), lista.end(), [](GameObject* o) {
   return o->m_objectID == 899 || o->m_objectID == 901 || o->m_objectID == 2903;
  }), lista.end());
  if (!revisarCantidad(lista)) return;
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
  // Fuerza: cuanto acompana a la camara (mas alto = se ve mas lejos)
  crearTexto(fmt::format("1,901,2,15,3,{},10,999,51,{},141,1,143,{:.2f};", 465 + f->capa * 30, grupo, f->fuerza / 100.f));
  aviso(fmt::format("Paralax: {} objetos en el grupo {}", hechos, grupo));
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

 // ================= Iman y enlazar =================
 bool enlazable(GameObject* o) {
  return o->m_objectID != 899 && o->m_objectID != 901 && o->m_objectID != 2903;
 }

 void marcarVistos() {
  auto f = m_fields.self();
  f->vistos.clear();
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) f->vistos.insert(obj);
  f->cantidad = m_editorLayer->m_objects->count();
 }

 // Une los objetos junto con todo lo que ya tenian enlazado
 void enlazar(std::vector<GameObject*> const& lista) {
  std::unordered_set<GameObject*> juntos(lista.begin(), lista.end());
  std::unordered_set<int> links;
  for (auto obj : lista) if (obj->m_linkedGroup > 0) links.insert(obj->m_linkedGroup);
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (links.count(obj->m_linkedGroup)) juntos.insert(obj);
  }
  if (juntos.size() < 2) return;
  unirLista({juntos.begin(), juntos.end()}, true);
 }

 bool cerca(GameObject* a, GameObject* b) {
  float x = std::abs(a->getPosition().x - b->getPosition().x) - 15.f * (std::abs(a->getScaleX()) + std::abs(b->getScaleX()));
  float y = std::abs(a->getPosition().y - b->getPosition().y) - 15.f * (std::abs(a->getScaleY()) + std::abs(b->getScaleY()));
  return x <= 3.f && y <= 3.f;
 }

 void imanar(std::vector<GameObject*> const& puestos) {
  if (puestos.empty() || puestos.size() > 100) return;
  for (auto nuevo : puestos) {
   if (!enlazable(nuevo)) continue;
   std::vector<GameObject*> junto = {nuevo};
   for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
    if (obj != nuevo && obj->m_editorLayer == nuevo->m_editorLayer && enlazable(obj) && cerca(nuevo, obj)) junto.push_back(obj);
   }
   if (junto.size() > 1) enlazar(junto);
  }
 }

 void revisarNuevos() {
  auto f = m_fields.self();
  if (!f->iman || m_editorLayer->m_objects->count() == f->cantidad) return;
  std::vector<GameObject*> puestos;
  if (!activo()) {
   for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
    if (!f->vistos.count(obj)) puestos.push_back(obj);
   }
  }
  marcarVistos();
  imanar(puestos);
 }

 // Tambien enlaza lo que se arrastra hasta quedar pegado a otro
 void imanarSeleccion() {
  if (!m_fields->iman) return;
  std::vector<GameObject*> lista;
  if (m_selectedObject) lista.push_back(m_selectedObject);
  else if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  imanar(lista);
 }

 // ================= Grupo entre trigger y objeto =================
 bool usaGrupo(int id) {
  static const std::unordered_set<int> ids = {901, 1006, 1007, 1049, 1268, 1346, 1347, 1585, 1616, 1814,
   1815, 2067, 3006, 3007, 3008, 3009, 3010, 3016};
  return ids.count(id) > 0;
 }

 std::string leerClave(std::string const& datos, std::string const& clave) {
  std::stringstream ss(datos);
  std::string k, v;
  while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) if (k == clave) return v;
  return "";
 }

 std::string ponerClave(std::string const& datos, std::string const& clave, std::string const& valorNuevo) {
  std::stringstream ss(datos);
  std::string k, v, res;
  bool estaba = false;
  while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) {
   if (k == clave) { v = valorNuevo; estaba = true; }
   if (!res.empty()) res += ",";
   res += k + "," + v;
  }
  if (!estaba) res += "," + clave + "," + valorNuevo;
  return res;
 }

 // Vuelve a crear el objeto con los datos nuevos y lo anota para deshacer
 GameObject* cambiarDatos(GameObject* obj, std::string const& datos, Paso& paso) {
  std::string antes = obj->getSaveString(m_editorLayer);
  auto nuevos = m_editorLayer->createObjectsFromString(datos + ";", true, true);
  if (!nuevos || nuevos->count() == 0) return nullptr;
  auto nuevo = static_cast<GameObject*>(nuevos->objectAtIndex(0));
  reponerCanal(nuevo);
  paso.quitados.push_back({antes, Ref<GameObject>(obj)});
  paso.creados.push_back(nuevo);
  cambiarReferencia(obj, nuevo);
  m_editorLayer->removeObject(obj, true);
  return nuevo;
 }

 GameObject* objetoEn(CCPoint p, GameObject* menos) {
  GameObject* elegido = nullptr;
  float mejor = 100000.f;
  int capa = m_editorLayer->m_currentLayer;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (obj == menos || (capa != -1 && obj->m_editorLayer != capa)) continue;
   CCPoint d = obj->getPosition() - p;
   if (std::abs(d.x) > 15.f * std::abs(obj->getScaleX()) + 3.f) continue;
   if (std::abs(d.y) > 15.f * std::abs(obj->getScaleY()) + 3.f) continue;
   float dist = ccpDistance(obj->getPosition(), p);
   if (dist < mejor) { mejor = dist; elegido = obj; }
  }
  return elegido;
 }

 void unirGrupo(GameObject* trigger, GameObject* obj) {
  std::string dt = trigger->getSaveString(m_editorLayer);
  std::string dobj = obj->getSaveString(m_editorLayer);
  int destino = std::atoi(leerClave(dt, "51").c_str());
  std::string grupos = leerClave(dobj, "57");
  if (destino > 0 && ("." + grupos + ".").find(fmt::format(".{}.", destino)) != std::string::npos) {
   return aviso(fmt::format("Ya comparten el grupo {}", destino));
  }
  if (destino > 0 && !grupos.empty()) return aviso("Los dos ya tienen grupo: no cambie nada");
  int g = destino;
  if (g <= 0 && !grupos.empty()) g = std::atoi(grupos.c_str());
  if (g <= 0) {
   std::unordered_set<int> usados;
   g = m_editorLayer->getNextFreeGroupID(usados);
  }
  this->deselectAll();
  auto& paso = nuevoPaso();
  if (grupos.empty()) cambiarDatos(obj, ponerClave(dobj, "57", fmt::format("{}", g)), paso);
  GameObject* quedo = trigger;
  if (destino <= 0) {
   auto texto = ponerClave(dt, "51", fmt::format("{}", g));
   // Pulse: ademas hay que decirle que apunta a un grupo
   if (trigger->m_objectID == 1006) texto = ponerClave(texto, "52", "1");
   if (auto nuevo = cambiarDatos(trigger, texto, paso)) quedo = nuevo;
  }
  // El trigger queda seleccionado para seguir tocando objetos
  this->selectObject(quedo, true);
  this->updateButtons();
  aviso(fmt::format("Grupo {}", g));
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
  auto copia = [&](GameObject* obj, float dx, float dy, float e#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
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
 ENLAZAR, IMAN, FX_ARCO, FX_OSCURO, FX_CONTRASTE, FX_SEPIA, FX_DEGRADE, GRUPO,
 PESTANA = 200, FAMILIA = 250, PARAM = 300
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
 CCDrawNode* caja;
 CCLabelBMFont* label;
 int pestana;
 int accion;
};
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
  bool iman = false, grupo = false;
  int gradSucio = 0;
  unsigned int cantidad = 0;
  std::unordered_set<GameObject*> vistos;
  std::unordered_set<int> canalesTrig;
  std::map<std::string, int> trigs;
  std::vector<std::pair<int, int>> grads;
  CCNode* fotos = nullptr;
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
  f->estado = texto3(0.33f);
  f->textoBarras = texto3(0.25f);
  f->textoSlider = texto3(0.32f);

  for (int a : {MENU, DIBUJAR, BORRAR, BALDE, DIFUMINAR, DESHACER, REHACER, APAGAR}) crear(-1, a);
  for (int a : {CASILLA1, CASILLA2, CASILLA3, CASILLA4}) crear(-3, a);
  crear(-4, IMAN);
  crear(-4, GRUPO);
  for (int i = 0; i < 17; i++) crear(-2, PESTANA + i);
  auto grupo = [this](int p, std::initializer_list<int> lista) { for (int a : lista) crear(p, a); };
  auto P = [](int p) { return PARAM + p; };
  grupo(0, {TIPO, P(P_TAM), P(P_OPAC), P(P_SEPAR), P(P_SEPAZAR), P(P_DISP), P(P_PREDIC), P(P_OBJS), PREVIA, ENLAZAR});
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
   FX_ARCO, FX_OSCURO, FX_CONTRASTE, FX_SEPIA, FX_DEGRADE, ENLAZAR,
   P(P_FUERZA), P(P_LUZ), P(P_CALIDAD), UNIR_AUTO, UNIR_ULTIMO, UNIR_CAPA, SEPARAR,
   BALDE, REL_TRI, MOLD_EMPUJAR, MOLD_INFLAR, MOLD_PINCHAR, MOLD_REMOLINO, PARALAX, GRAD_A, GRAD_B});
  grupo(15, {BALDE, RELLENO, REL_TRI, TRIANGULO, LIBRE, COLOR, P(P_TAM), P(P_SOLAPE)});
  grupo(16, {MOLD_EMPUJAR, MOLD_INFLAR, MOLD_PINCHAR, MOLD_REMOLINO, P(P_TAM), P(P_FUERZA)});
  grupo(13, {DIFUMINAR, DIF_MODO, DIF_SUAVIZAR, DIF_DESENFOCAR, P(P_FUERZA), P(P_TAM), P(P_CALIDAD), P(P_MAXOBJ)});
  grupo(14, {TEMA, COL_ACENTO, COL_PANEL, COL_TEXTO, P(P_REDONDO), P(P_TEXTO), P(P_TRANSP), SONIDO, P(P_VOL), P(P_TONOSON),
   SON_EVENTO, SON_ARCHIVO, SON_PROBAR});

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
  auto caja = CCDrawNode::create();
  nodo->addChild(caja);
  auto label = CCLabelBMFont::create("-", "bigFont.fnt");
  label->setPosition({32.f, 13.f});
  nodo->addChild(label, 1);
  auto item = CCMenuItemSpriteExtra::create(nodo, this, menu_selector(MiEditor::alBoton));
  item->setTag(accion);
  m_fields->menu->addChild(item);
  m_fields->botones.push_back({item, caja, label, pestana, accion});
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
  static const char* tabs[] = {"Pincel", "Brochas", "Formas", "Color", "Textura", "Trazo", "Capas", "Anim", "Optim", "3D", "Galeria", "Vista", "FX", "Difumina", "Estilo", "Rellenar", "Moldear"};
  static const char* tipos[] = {"Normal", "Difuso", "Glow"};
  static const char* sonidos[] = {"Mudo", "Son Suave", "Son Arcade", "Son Cofre", "Son Magia", "Son Retro", "Son Propio"};
  static const char* temas[] = {"Amarillo", "Cian", "Rosa", "Verde", "Blanco", "Naranja", "Violeta", "Rojo", "Propio"};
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
    static const char* modos[] = {"Mezclar", "Empujar", "Inflar", "Pinchar", "Remolino", "Glow", "Enlazar"};
    return modos[f->modoDif % 7];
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
   case ENLAZAR: return "Enlazar";
   case IMAN: return siNo("Iman", f->iman);
   case GRUPO: return siNo("Grupo", f->grupo);
   case FX_ARCO: return "Arcoiris";
   case FX_OSCURO: return "Oscurecer";
   case FX_CONTRASTE: return "Contraste";
   case FX_SEPIA: return "Sepia";
   case FX_DEGRADE: return "Degrade 1-2";
   default: return "";
  }
 }

 bool encendido(int a) {
  auto f = m_fields.self();
  if (a >= PARAM) return f->param == a - PARAM;
  if (a >= FAMILIA) return f->familia == a - FAMILIA;
  if (a >= PESTANA) return f->pestana == a - PESTANA;
  if (a >= LIBRE && a <= DEGRADADO) return f->forma == a - LIBRE;
  switch (a) {
   case DIBUJAR: return f->dibujar;
   case DIFUMINAR: return f->difuminar;
   case ENLAZAR: return f->difuminar && f->modoDif == 6;
   case IMAN: return f->iman;
   case GRUPO: return f->grupo;
   case UNIR_AUTO: return f->unirAuto;
   case BORRAR: return f->borrar;
   case BALDE: return f->balde;
   case COPIAR: return f->copiando;
   case PREVIA: return f->previa;
   case RELLENO: return f->relleno;
   case REL_TRI: return f->relTri;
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
 void actualizar() {
  auto f = m_fields.self();
  auto win = CCDirector::get()->getWinSize();
  bool h = f->horizontal;
  float e = f->escala * (h ? 1.f : 0.85f);
  bool girado = !h && f->textoGirado;
  auto c = ccc4FFromccc3B(acentoTema());
  auto pc = ccc4FFromccc3B(f->panelColor);
  ccColor4F fondoBoton = {pc.r * 1.6f + 0.03f, pc.g * 1.6f + 0.03f, pc.b * 1.6f + 0.03f, f->transp};
  float x0 = win.width, y0 = win.height, x1 = 0, y1 = 0;
  int n = 0, t = 0, q = 0, total = 0, pestanas = 0;
  for (auto& b : f->botones) {
   if (b.pestana == f->pestana) total++;
   if (b.pestana == -2) pestanas++;
  }
  int filas = (total + 5) / 6;
  int porCol = girado ? 4 : 8;
  int colsTab = (pestanas + porCol - 1) / porCol;
  float escalaArriba = std::min(f->escala, (win.width - 10) / (8 * 66.f));
  for (auto& b : f->botones) {
   bool tab = b.pestana == -2;
   bool on = encendido(b.accion);
   b.label->setString(texto(b.accion).c_str());
   b.label->limitLabelWidth(56.f, 0.36f * f->letra, 0.1f);
   b.label->setColor(on ? ccColor3B{10, 10, 10} : (tab ? acentoTema() : f->textoColor));
   b.caja->clear();
   ccColor4F borde = {c.r, c.g, c.b, tab ? 0.9f : 0.25f};
   cajita(b.caja, {1, 1}, {63, 23}, on ? c : fondoBoton, borde);
   if (b.pestana == -1) {
    b.item->setScale(escalaArriba);
    b.item->m_baseScale = escalaArriba;
    b.item->setPosition({win.width / 2 + (q++ - 3.5f) * 66.f * escalaArriba, win.height - 15});
    continue;
   }
   if (b.pestana == -3) {
    int i = b.accion - CASILLA1;
    bool ver3 = f->abierto || activo();
    b.item->setVisible(ver3);
    b.item->setEnabled(ver3);
    b.item->setScale(0.8f);
    b.item->m_baseScale = 0.8f;
    CCPoint pc3 = {h ? win.width - 172.f : 172.f, win.height / 2 + (1.5f - i) * 30.f - 10.f};
    b.item->setPosition(pc3);
    b.label->limitLabelWidth(56.f, 0.6f, 0.1f);
    continue;
   }
   if (b.pestana == -4) {
    b.item->setScale(0.85f);
    b.item->m_baseScale = 0.85f;
    b.item->setPosition({h ? win.width - 45.f : 45.f, win.height - (b.accion == GRUPO ? 86.f : 62.f)});
    continue;
   }
   b.item->setScale(e);
   b.item->m_baseScale = e;
   b.item->setRotation(girado ? -90.f : 0.f);
   bool ver = f->abierto && (tab || b.pestana == f->pestana);
   b.item->setVisible(ver);
   b.item->setEnabled(ver);
   if (!ver) continue;
   int i = tab ? t++ : n++;
   CCPoint p;
   float sep = f->espacio;
   if (h) {
    int porFila = (pestanas + 1) / 2;
    p = tab
     ? CCPoint{win.width / 2 + (i % porFila - (porFila - 1) / 2.f) * 66.f * e * sep, 16.f + (1 - i / porFila) * 26.f * e * sep}
     : CCPoint{win.width / 2 + (i % 6 - 2.5f) * 66.f * e * sep, 22.f + (2 + filas - 1 - i / 6) * 26.f * e * sep};
   } else {
    float ancho = (girado ? 26.f : 66.f) * e * sep;
    float alto = (girado ? 66.f : 26.f) * e * sep;
    int col = tab ? i / porCol : colsTab + i / porCol;
    float desdeBorde = 4.f + ancho * (col + 0.5f) + (tab ? 0.f : 6.f);
    p = CCPoint{f->ladoIzq ? 165.f + desdeBorde : win.width - desdeBorde, win.height - 46 - alto * (i % porCol + 0.5f)};
   }
   p = CCPoint{p.x + f->dx, p.y + f->dy};
   b.item->setPosition(p);
   float mx = (girado ? 13.f : 33.f) * e, my = (girado ? 33.f : 13.f) * e;
   x0 = std::min(x0, p.x - mx);
   x1 = std::max(x1, p.x + mx);
   y0 = std::min(y0, p.y - my);
   y1 = std::max(y1, p.y + my);
  }
  f->panel->clear();
  f->panelA = CCPoint{x0, y0};
  f->panelB = CCPoint{x1, y1};
  if (f->abierto) {
   f->panelA = CCPoint{x0 - 7, y0 - 7};
   f->panelB = CCPoint{x1 + 7, y1 + 15};
   cajita(f->panel, f->panelA, f->panelB, {pc.r, pc.g, pc.b, f->transp * 0.95f}, c);
   // Agarradera para arrastrar el panel
   float medio = (x0 + x1) / 2;
   f->panel->drawSegment({medio - 18, y1 + 8}, {medio + 18, y1 + 8}, 2.5f, c);
  }

  std::string modo = f->dibujar ? "DIBUJANDO" : f->borrar ? "BORRANDO" : f->balde ? "BALDE" : f->difuminar ? (f->modoDif >= 1 && f->modoDif <= 4 ? "MOLDEANDO" : f->modoDif == 6 ? "ENLAZANDO" : "DIFUMINANDO") : "";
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
  bool lados = activo() || f->abierto;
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
  if (activo() || f->abierto) {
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
  if (f->abierto || activo()) {
   for (auto& b : f->botones) {
    if (b.pestana != -3) continue;
    int id = f->casillas[b.accion - CASILLA1];
    if (id > 0) foto(id, b.item->getPosition(), 0.5f, 0.5f, 0.f, {255, 255, 255}, 1.f);
   }
  }
  bool galeria = f->pestana == 10;
  if (!f->abierto || (!galeria && !f->previa)) return;
  auto win = CCDirector::get()->getWinSize();
  float cx = win.width / 2 - (f->horizontal ? 0.f : 40.f);
  float cy = win.height - 112;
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
  struct Pieza { int id; float x, y, ex, ey, giro, h, s, v; };
  std::vector<Pieza> piezas;
  std::stringstream ss(datos);
  std::string objeto;
  while (std::getline(ss, objeto, ';')) {
   std::stringstream so(objeto);
   std::string k, v;
   Pieza p = {0, 0, 0, 1, 1, 0, 0, 0, 1};
   while (std::getline(so, k, ',') && std::getline(so, v, ',')) {
    float n = std::strtof(v.c_str(), nullptr);
    if (k == "1") p.id = static_cast<int>(n);
    else if (k == "2") p.x = n;
    else if (k == "3") p.y = n;
    else if (k == "6") p.giro = n;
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
  if (piezas.empty()) return;
  float x0 = piezas[0].x, x1 = x0, y0 = piezas[0].y, y1 = y0;
  for (auto& p : piezas) {
   x0 = std::min(x0, p.x - 15 * std::abs(p.ex)); x1 = std::max(x1, p.x + 15 * std::abs(p.ex));
   y0 = std::min(y0, p.y - 15 * std::abs(p.ey)); y1 = std::max(y1, p.y + 15 * std::abs(p.ey));
  }
  float k = std::min({1.f, 190.f / std::max(1.f, x1 - x0), 70.f / std::max(1.f, y1 - y0)});
  size_t salto = piezas.size() / 500 + 1;
  for (size_t i = 0; i < piezas.size(); i += salto) {
   auto& p = piezas[i];
   CCPoint pos = {centro.x + (p.x - (x0 + x1) / 2) * k, centro.y + (p.y - (y0 + y1) / 2) * k};
   foto(p.id, pos, p.ex * k, p.ey * k, p.giro, hsvARGB(p.h, p.s, p.v), 1.f);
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
    m_fields->gradSucio = 15;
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
  if (a >= PARAM) f->param = a - PARAM;
  else if (a >= FAMILIA) { f->familia = a - FAMILIA; usarPincel(); }
  else if (a >= PESTANA) { f->pestana = a - PESTANA; evento = 1; }
  else if (a >= LIBRE && a <= DEGRADADO) f->forma = a - LIBRE;
  else switch (a) {
   case MENU: f->abierto = !f->abierto; evento = 2; break;
   case DIBUJAR: cambiarModo(!f->dibujar, false, false); evento = 2; break;
   case DIFUMINAR:
    if (f->modoDif == 6) f->modoDif = 0;
    cambiarModo(false, false, false, !f->difuminar); evento = 2; break;
   case ENLAZAR: {
    bool prender = !(f->difuminar && f->modoDif == 6);
    f->modoDif = 6;
    cambiarModo(false, false, false, prender);
    evento = 2;
    break;
   }
   case GRUPO:
    f->grupo = !f->grupo;
    aviso(f->grupo ? "Selecciona un trigger y toca un objeto" : "Grupo apagado");
    evento = 2;
    break;
   case IMAN:
    f->iman = !f->iman;
    aviso(f->iman ? "Iman activado" : "Iman apagado");
    evento = 2;
    break;
   case REHACER: rehacer(); evento = 4; break;
   case UNIR_AUTO: f->unirAuto = !f->unirAuto; break;
   case UNIR_ULTIMO: unirUltimo(); evento = 7; break;
   case UNIR_CAPA: unirLista(objetivos(), true); evento = 7; break;
   case SEPARAR: unirLista(objetivos(), false); evento = 7; break;
   case FX_SOMBRA: case FX_BORDE: case FX_NEON: fxCopias(a); evento = 7; break;
   case FX_GRIS: case FX_INVERTIR: case FX_TONO: case FX_LUZ: case FX_RUIDO:
   case FX_PIXEL: case FX_ESPEJOH: case FX_ESPEJOV: case FX_TEMBLOR:
   case FX_ARCO: case FX_OSCURO: case FX_CONTRASTE: case FX_SEPIA: case FX_DEGRADE: fxCambio(a); evento = 7; break;
   case DIF_MODO: f->modoDif = (f->modoDif + 1) % 7; break;
   case MOLD_EMPUJAR: case MOLD_INFLAR: case MOLD_PINCHAR: case MOLD_REMOLINO: {
    int modo = a - MOLD_EMPUJAR + 1;
    bool prender = !(f->difuminar && f->modoDif == modo);
    f->modoDif = modo;
    cambiarModo(false, false, false, prender);
    evento = 2;
    break;
   }
   case PARALAX: crearParalax(); evento = 7; break;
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
  // Lo que crean los botones del mod no lo enlaza el iman
  marcarVistos();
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
  f->grupo = f->iman = f->copiando = f->play = f->animar = f->fondoElegido = f->abierto = false;
  f->casilla = -1;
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
  // El degradado se redibuja varios cuadros para que tome el color nuevo
  if (m_fields->gradSucio > 0) {
   m_fields->gradSucio--;
   m_editorLayer->updateGradientLayers();
  }
  revisarNuevos();
  if (m_fields->play) m_fields->tiempo += dt;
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
  if (f->forma == 0) predecir();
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
  if (id > 890) id = 600;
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
  auto f = m_fields.self();
  std::vector<GameObject*> lista;
  if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  if (lista.empty()) lista = deCapa(f->capa);
  lista.erase(std::remove_if(lista.begin(), lista.end(), [](GameObject* o) {
   return o->m_objectID == 899 || o->m_objectID == 901 || o->m_objectID == 2903;
  }), lista.end());
  if (!revisarCantidad(lista)) return;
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
  // Fuerza: cuanto acompana a la camara (mas alto = se ve mas lejos)
  crearTexto(fmt::format("1,901,2,15,3,{},10,999,51,{},141,1,143,{:.2f};", 465 + f->capa * 30, grupo, f->fuerza / 100.f));
  aviso(fmt::format("Paralax: {} objetos en el grupo {}", hechos, grupo));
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

 // ================= Iman y enlazar =================
 bool enlazable(GameObject* o) {
  return o->m_objectID != 899 && o->m_objectID != 901 && o->m_objectID != 2903;
 }

 void marcarVistos() {
  auto f = m_fields.self();
  f->vistos.clear();
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) f->vistos.insert(obj);
  f->cantidad = m_editorLayer->m_objects->count();
 }

 // Une los objetos junto con todo lo que ya tenian enlazado
 void enlazar(std::vector<GameObject*> const& lista) {
  std::unordered_set<GameObject*> juntos(lista.begin(), lista.end());
  std::unordered_set<int> links;
  for (auto obj : lista) if (obj->m_linkedGroup > 0) links.insert(obj->m_linkedGroup);
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (links.count(obj->m_linkedGroup)) juntos.insert(obj);
  }
  if (juntos.size() < 2) return;
  unirLista({juntos.begin(), juntos.end()}, true);
 }

 bool cerca(GameObject* a, GameObject* b) {
  float x = std::abs(a->getPosition().x - b->getPosition().x) - 15.f * (std::abs(a->getScaleX()) + std::abs(b->getScaleX()));
  float y = std::abs(a->getPosition().y - b->getPosition().y) - 15.f * (std::abs(a->getScaleY()) + std::abs(b->getScaleY()));
  return x <= 3.f && y <= 3.f;
 }

 void imanar(std::vector<GameObject*> const& puestos) {
  if (puestos.empty() || puestos.size() > 100) return;
  for (auto nuevo : puestos) {
   if (!enlazable(nuevo)) continue;
   std::vector<GameObject*> junto = {nuevo};
   for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
    if (obj != nuevo && obj->m_editorLayer == nuevo->m_editorLayer && enlazable(obj) && cerca(nuevo, obj)) junto.push_back(obj);
   }
   if (junto.size() > 1) enlazar(junto);
  }
 }

 void revisarNuevos() {
  auto f = m_fields.self();
  if (!f->iman || m_editorLayer->m_objects->count() == f->cantidad) return;
  std::vector<GameObject*> puestos;
  if (!activo()) {
   for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
    if (!f->vistos.count(obj)) puestos.push_back(obj);
   }
  }
  marcarVistos();
  imanar(puestos);
 }

 // Tambien enlaza lo que se arrastra hasta quedar pegado a otro
 void imanarSeleccion() {
  if (!m_fields->iman) return;
  std::vector<GameObject*> lista;
  if (m_selectedObject) lista.push_back(m_selectedObject);
  else if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  imanar(lista);
 }

 // ================= Grupo entre trigger y objeto =================
 bool usaGrupo(int id) {
  static const std::unordered_set<int> ids = {901, 1006, 1007, 1049, 1268, 1346, 1347, 1585, 1616, 1814,
   1815, 2067, 3006, 3007, 3008, 3009, 3010, 3016};
  return ids.count(id) > 0;
 }

 std::string leerClave(std::string const& datos, std::string const& clave) {
  std::stringstream ss(datos);
  std::string k, v;
  while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) if (k == clave) return v;
  return "";
 }

 std::string ponerClave(std::string const& datos, std::string const& clave, std::string const& valorNuevo) {
  std::stringstream ss(datos);
  std::string k, v, res;
  bool estaba = false;
  while (std::getline(ss, k, ',') && std::getline(ss, v, ',')) {
   if (k == clave) { v = valorNuevo; estaba = true; }
   if (!res.empty()) res += ",";
   res += k + "," + v;
  }
  if (!estaba) res += "," + clave + "," + valorNuevo;
  return res;
 }

 // Vuelve a crear el objeto con los datos nuevos y lo anota para deshacer
 GameObject* cambiarDatos(GameObject* obj, std::string const& datos, Paso& paso) {
  std::string antes = obj->getSaveString(m_editorLayer);
  auto nuevos = m_editorLayer->createObjectsFromString(datos + ";", true, true);
  if (!nuevos || nuevos->count() == 0) return nullptr;
  auto nuevo = static_cast<GameObject*>(nuevos->objectAtIndex(0));
  reponerCanal(nuevo);
  paso.quitados.push_back({antes, Ref<GameObject>(obj)});
  paso.creados.push_back(nuevo);
  cambiarReferencia(obj, nuevo);
  m_editorLayer->removeObject(obj, true);
  return nuevo;
 }

 GameObject* objetoEn(CCPoint p, GameObject* menos) {
  GameObject* elegido = nullptr;
  float mejor = 100000.f;
  int capa = m_editorLayer->m_currentLayer;
  for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
   if (obj == menos || (capa != -1 && obj->m_editorLayer != capa)) continue;
   CCPoint d = obj->getPosition() - p;
   if (std::abs(d.x) > 15.f * std::abs(obj->getScaleX()) + 3.f) continue;
   if (std::abs(d.y) > 15.f * std::abs(obj->getScaleY()) + 3.f) continue;
   float dist = ccpDistance(obj->getPosition(), p);
   if (dist < mejor) { mejor = dist; elegido = obj; }
  }
  return elegido;
 }

 void unirGrupo(GameObject* trigger, GameObject* obj) {
  std::string dt = trigger->getSaveString(m_editorLayer);
  std::string dobj = obj->getSaveString(m_editorLayer);
  int destino = std::atoi(leerClave(dt, "51").c_str());
  std::string grupos = leerClave(dobj, "57");
  if (destino > 0 && ("." + grupos + ".").find(fmt::format(".{}.", destino)) != std::string::npos) {
   return aviso(fmt::format("Ya comparten el grupo {}", destino));
  }
  if (destino > 0 && !grupos.empty()) return aviso("Los dos ya tienen grupo: no cambie nada");
  int g = destino;
  if (g <= 0 && !grupos.empty()) g = std::atoi(grupos.c_str());
  if (g <= 0) {
   std::unordered_set<int> usados;
   g = m_editorLayer->getNextFreeGroupID(usados);
  }
  this->deselectAll();
  auto& paso = nuevoPaso();
  if (grupos.empty()) cambiarDatos(obj, ponerClave(dobj, "57", fmt::format("{}", g)), paso);
  GameObject* quedo = trigger;
  if (destino <= 0) {
   auto texto = ponerClave(dt, "51", fmt::format("{}", g));
   // Pulse: ademas hay que decirle que apunta a un grupo
   if (trigger->m_objectID == 1006) texto = ponerClave(texto, "52", "1");
   if (auto nuevo = cambiarDatos(trigger, texto, paso)) quedo = nuevo;
  }
  // El trigger queda seleccionado para seguir tocando objetos
  this->selectObject(quedo, true);
  this->updateButtons();
  aviso(fmt::format("Grupo {}", g));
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
  float izq = lista.front()->getPosition().x, der = izq;
  for (auto obj : lista) {
   izq = std::min(izq, obj->getPosition().x);
   der = std::max(der, obj->getPosition().x);
  }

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
    } else if (cual == FX_OSCURO) {
     c = {mezclar(c.r, 0.f, k * 0.7f), mezclar(c.g, 0.f, k * 0.7f), mezclar(c.b, 0.f, k * 0.7f)};
    } else if (cual == FX_CONTRASTE) {
     auto subir = [k](int x) { return static_cast<GLubyte>(std::clamp(128.f + (x - 128) * (1.f + k), 0.f, 255.f)); };
     c = {subir(c.r), subir(c.g), subir(c.b)};
    } else if (cual == FX_SEPIA) {
     float g = c.r * 0.3f + c.g * 0.59f + c.b * 0.11f;
     c = {mezclar(c.r, g * 1.15f, k), mezclar(c.g, g * 0.9f, k), mezclar(c.b, g * 0.65f, k)};
    } else if (cual == FX_ARCO || cual == FX_DEGRADE) {
     float t = der > izq ? (o->getPosition().x - izq) / (der - izq) : 0.f;
     if (cual == FX_ARCO) c = hsvARGB(t * 300.f, std::max(k, 0.4f), 1.f);
     else c = {mezclar(f->color.r, f->color2.r, t), mezclar(f->color.g, f->color2.g, t), mezclar(f->color.b, f->color2.b, t)};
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
  float radio = radioDifuminar();
  int modo = f->modoDif;
  if (modo == 6) {
   std::vector<GameObject*> pasados;
   for (auto obj : deCapa(f->capa)) {
    if (!enlazable(obj)) continue;
    for (size_t i = 1; i < f->trazo.size(); i++) {
     CCPoint a = f->trazo[i - 1], d = f->trazo[i] - a, q = obj->getPosition() - a;
     float largo = d.x * d.x + d.y * d.y;
     float t = largo > 0.f ? std::clamp((q.x * d.x + q.y * d.y) / largo, 0.f, 1.f) : 0.f;
     if (ccpDistance(obj->getPosition(), a + d * t) <= radio) { pasados.push_back(obj); break; }
    }
   }
   if (pasados.size() < 2) return aviso("Pasa el dedo por 2 objetos o mas");
   enlazar(pasados);
   return aviso(fmt::format("Enlazados {} objetos", pasados.size()));
  }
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

 // Guarda la seleccion (sirve para block design) o, si no hay, todo el dibujo
 void guardarDibujo() {
  std::vector<GameObject*> lista;
  if (auto sel = this->getSelectedObjects()) {
   for (auto obj : CCArrayExt<GameObject*>(sel)) lista.push_back(obj);
  }
  if (lista.empty()) lista = dibujo();
  if (lista.empty()) return aviso("No hay nada para guardar");
  if (lista.size() > 4000) return aviso("Demasiados objetos (max 4000)");
  CCPoint centro = {0, 0};
  for (auto obj : lista) centro = centro + obj->getPosition();
  centro = centro * (1.f / lista.size());
  std::string datos;
  for (auto obj : lista) {
   std::string s = obj->getSaveString(m_editorLayer);
   datos += moverTexto(s, -centro.x, -centro.y) + ";";
  }
  Mod::get()->setSavedValue<std::string>(fmt::format("dib{}", m_fields->ranura), datos);
  aviso(fmt::format("Guardados {} objetos", lista.size()));
 }

 // Pone lo guardado en el centro de la pantalla
 void insertarDibujo() {
  auto f = m_fields.self();
  auto datos = Mod::get()->getSavedValue<std::string>(fmt::format("dib{}", f->ranura), "");
  if (datos.empty()) return aviso("Ranura vacia");
  auto win = CCDirector::get()->getWinSize();
  CCPoint c = enElNivel(CCPoint{win.width / 2, win.height / 2});
  std::stringstream ss(datos);
  std::string objeto, todo;
  while (std::getline(ss, objeto, ';')) todo += moverTexto(objeto, c.x, c.y) + ";";
  auto nuevos = m_editorLayer->createObjectsFromString(todo, true, true);
  if (!nuevos) return;
  auto& paso = nuevoPaso();
  for (auto obj : CCArrayExt<GameObject*>(nuevos)) {
   paso.creados.push_back(obj);
   if (!obj->m_baseColor) continue;
   int id = obj->m_baseColor->m_colorID;
   if (id > 900 && id <= 920) prepararCanal(id, {255, 255, 255}, (id - 900) / 20.f, false);
   if (id > 940 && id <= 960) prepararCanal(id, {255, 255, 255}, (id - 940) / 20.f, true);
  }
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
   float seguir = 1.f - 0.8f * f->predic / 100.f;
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
  if (!activo()) {
   GameObject* trigger = f->grupo && m_selectedObject && usaGrupo(m_selectedObject->m_objectID) ? m_selectedObject : nullptr;
   // Solo cuenta un toque, no un arrastre para mover la camara
   bool esToque = ccpDistance(toque->getStartLocation(), toque->getLocation()) < 10.f;
   EditorUI::ccTouchEnded(toque, evento);
   if (trigger && esToque && m_editorLayer->m_objects->containsObject(trigger)) {
    if (auto obj = objetoEn(enElNivel(toque->getLocation()), trigger)) {
     unirGrupo(trigger, obj);
     marcarVistos();
     return;
    }
   }
   imanarSeleccion();
   return;
  }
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
};
// FIN DEL ARCHIVO
