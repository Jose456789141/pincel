#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <vector>

using namespace geode::prelude;

class $modify(MiEditor, EditorUI) {
    struct Fields {
        bool listo = false, dibujar = false, borrar = false, balde = false, copiando = false;
        bool gesto = false, horizontal = false, fondoElegido = false;
        int capa = 0, barraActiva = 0;
        int predic = 50, objetos = 0;
        int varRot = 0, varTam = 0, matiz = 0, satur = 0, brillo = 0;
        short capaEditor = -1;
        float tam = 0.2f;
        std::array<float, 99> opacidad{};
        CCTouch* dedo1 = nullptr;
        CCTouch* dedo2 = nullptr;
        CCTouch* dedoBarra = nullptr;
        CCTouch* dedoCopia = nullptr;
        std::vector<CCPoint> trazo;
        std::vector<Ref<CCNode>> ocultos;
        std::vector<std::vector<Ref<GameObject>>> historial;
        std::vector<CCNode*> items;
        CCMenu* menuAbrir = nullptr;
        CCMenu* panel = nullptr;
        CCDrawNode* barras = nullptr;
        CCDrawNode* vista = nullptr;
        CCLabelBMFont* textoBarras = nullptr;
        CCLabelBMFont* textoCapa = nullptr;
        CCSprite* muestra = nullptr;
        ButtonSprite* bDibujar = nullptr;
        ButtonSprite* bBorrar = nullptr;
        ButtonSprite* bBalde = nullptr;
        ButtonSprite* bPred = nullptr;
        ButtonSprite* bObj = nullptr;
        ButtonSprite* bRot = nullptr;
        ButtonSprite* bTam = nullptr;
        ButtonSprite* bMatiz = nullptr;
        ButtonSprite* bSatur = nullptr;
        ButtonSprite* bBrillo = nullptr;
        ccColor3B color = {255, 255, 255};
        ccColor3B fondo = {40, 125, 255};
        std::mt19937 azar{std::random_device{}()};
    };

    // ================= Interfaz =================
    bool init(LevelEditorLayer* nivel) {
        if (!EditorUI::init(nivel)) return false;
        auto f = m_fields.self();
        auto win = CCDirector::get()->getWinSize();
        for (int i = 0; i < 99; i++) {
            f->opacidad[i] = Mod::get()->getSavedValue<float>(clave(i), 1.f);
        }

        auto abrir = CCMenu::create();
        abrir->setPosition({0, 0});
        auto sprite = ButtonSprite::create("Pincel");
        sprite->setScale(0.5f);
        auto item = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(MiEditor::alAbrir));
        item->setPosition({win.width / 2, win.height - 20});
        abrir->addChild(item);
        this->addChild(abrir, 200);
        f->menuAbrir = abrir;

        auto panel = CCMenu::create();
        panel->setPosition({0, 0});
        f->panel = panel;
        f->bDibujar = boton("Dibujar", menu_selector(MiEditor::alDibujar));
        f->bBorrar = boton("Borrar", menu_selector(MiEditor::alBorrar));
        f->bBalde = boton("Balde", menu_selector(MiEditor::alBalde));
        boton("Copiar", menu_selector(MiEditor::alCopiar));

        auto muestra = CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
        muestra->setScale(0.6f);
        auto colorBtn = CCMenuItemSpriteExtra::create(muestra, this, menu_selector(MiEditor::alColor));
        panel->addChild(colorBtn);
        f->items.push_back(colorBtn);
        f->muestra = muestra;

        boton("Fondo", menu_selector(MiEditor::alFondo));
        f->bPred = boton("Predic", menu_selector(MiEditor::alPredictivo));
        f->bObj = boton("Objetos", menu_selector(MiEditor::alObjetos));
        f->bRot = boton("Rot", menu_selector(MiEditor::alVarRot));
        f->bTam = boton("Tam", menu_selector(MiEditor::alVarTam));
        f->bMatiz = boton("Matiz", menu_selector(MiEditor::alMatiz));
        f->bSatur = boton("Satur", menu_selector(MiEditor::alSatur));
        f->bBrillo = boton("Brillo", menu_selector(MiEditor::alBrillo));
        boton("Capa -", menu_selector(MiEditor::alCapaMenos));
        boton("Capa +", menu_selector(MiEditor::alCapaMas));
        boton("Deshacer", menu_selector(MiEditor::alDeshacer));
        boton("Girar menu", menu_selector(MiEditor::alGirar));

        auto textoCapa = CCLabelBMFont::create("", "bigFont.fnt");
        textoCapa->setScale(0.3f);
        panel->addChild(textoCapa);
        f->items.push_back(textoCapa);
        f->textoCapa = textoCapa;
        panel->setVisible(false);
        this->addChild(panel, 200);

        auto barras = CCDrawNode::create();
        this->addChild(barras, 200);
        f->barras = barras;
        auto textoBarras = CCLabelBMFont::create("Tam   Opac", "bigFont.fnt");
        textoBarras->setScale(0.3f);
        textoBarras->setPosition({52.f, win.height / 2 - 95});
        this->addChild(textoBarras, 200);
        f->textoBarras = textoBarras;

        // Trazos de la version 4: pasan a blanco comun
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            auto base = obj->m_baseColor;
            if (base && base->m_colorID >= 900 && base->m_colorID <= 998) base->m_colorID = 1011;
        }

        f->listo = true;
        acomodar();
        actualizarTextos();
        this->schedule(schedule_selector(MiEditor::cadaCuadro));
        return true;
    }

    ButtonSprite* boton(const char* texto, SEL_MenuHandler accion) {
        auto sprite = ButtonSprite::create(texto);
        sprite->setScale(0.45f);
        auto item = CCMenuItemSpriteExtra::create(sprite, this, accion);
        m_fields->panel->addChild(item);
        m_fields->items.push_back(item);
        return sprite;
    }

    // Vertical: columnas a la derecha. Horizontal: filas abajo
    void acomodar() {
        auto f = m_fields.self();
        auto win = CCDirector::get()->getWinSize();
        for (int i = 0; i < static_cast<int>(f->items.size()); i++) {
            if (f->horizontal) {
                f->items[i]->setPosition({win.width / 2 - 225 + (i % 6) * 90.f, 25.f + (i / 6) * 28.f});
            } else {
                f->items[i]->setPosition({win.width - 45 - (i / 7) * 90.f, win.height - 50 - (i % 7) * 30.f});
            }
        }
    }

    void aviso(std::string const& texto) {
        Notification::create(texto.c_str())->show();
    }

    bool activo() {
        return m_fields->dibujar || m_fields->borrar || m_fields->balde;
    }

    void poner(ButtonSprite* b, std::string const& texto) {
        b->setString(texto.c_str());
    }

    void actualizarTextos() {
        auto f = m_fields.self();
        poner(f->bDibujar, f->dibujar ? "Listo" : "Dibujar");
        poner(f->bBorrar, f->borrar ? "Listo" : "Borrar");
        poner(f->bBalde, f->balde ? "Listo" : "Balde");
        poner(f->bPred, fmt::format("Predic: {}%", f->predic));
        poner(f->bObj, f->objetos == 0 ? std::string("Objs: auto") : fmt::format("Objs: {}", f->objetos));
        poner(f->bRot, fmt::format("Rot: {}%", f->varRot));
        poner(f->bTam, fmt::format("Tam: {}%", f->varTam));
        poner(f->bMatiz, fmt::format("Matiz: {}%", f->matiz));
        poner(f->bSatur, fmt::format("Satur: {}%", f->satur));
        poner(f->bBrillo, fmt::format("Brillo: {}%", f->brillo));
        int op = static_cast<int>(std::round(f->opacidad[f->capa] * 100));
        auto capa = fmt::format("Capa {}: {}%", f->capa + 1, op);
        f->textoCapa->setString(capa.c_str());
        dibujarBarras();
    }

    // ---------- Barras verticales ----------
    float baseBarra() {
        return CCDirector::get()->getWinSize().height / 2 - 75;
    }

    void dibujarBarras() {
        auto f = m_fields.self();
        f->barras->clear();
        f->textoBarras->setVisible(activo());
        if (!activo()) return;
        float y = baseBarra();
        float valores[2] = {(f->tam - 0.05f) / 0.95f, (f->opacidad[f->capa] - 0.05f) / 0.95f};
        for (int i = 0; i < 2; i++) {
            float x = 30.f + i * 45.f;
            f->barras->drawSegment({x, y}, {x, y + 150}, 5.f, {0.f, 0.f, 0.f, 0.6f});
            f->barras->drawDot({x, y + 150 * valores[i]}, 11.f, {1.f, 1.f, 1.f, 1.f});
        }
    }

    void moverBarra(float yDedo) {
        auto f = m_fields.self();
        float v = std::clamp((yDedo - baseBarra()) / 150.f, 0.f, 1.f);
        float valor = 0.05f + v * 0.95f;
        if (f->barraActiva == 1) {
            f->tam = valor;
        } else {
            f->opacidad[f->capa] = valor;
            Mod::get()->setSavedValue<float>(clave(f->capa), valor);
        }
        actualizarTextos();
    }

    // ---------- Capas ----------
    std::string clave(int capa) {
        std::string nombre = m_editorLayer->m_level->m_levelName;
        return fmt::format("opacidad-{}-{}", nombre, capa);
    }

    // Opacidad solo en el editor, una por capa
    void aplicarVista() {
        auto f = m_fields.self();
        if (!f->listo) return;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            int capa = obj->m_editorLayer;
            auto base = obj->m_baseColor;
            if (!base || base->m_colorID != 1011 || capa < 0 || capa > 98) continue;
            float op = f->opacidad[capa];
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

    // ---------- Ocultar el HUD ----------
    void ocultarHUD() {
        auto f = m_fields.self();
        for (auto nodo : CCArrayExt<CCNode*>(this->getChildren())) {
            if (nodo == f->menuAbrir || nodo == f->panel || nodo == f->barras || nodo == f->textoBarras) continue;
            if (!nodo->isVisible()) continue;
            nodo->setVisible(false);
            f->ocultos.push_back(nodo);
        }
    }

    void cambiarModo(bool dibujar, bool borrar, bool balde) {
        auto f = m_fields.self();
        bool antes = activo();
        f->dibujar = dibujar;
        f->borrar = borrar;
        f->balde = balde;
        f->copiando = false;
        reiniciar();
        if (activo() && !antes) {
            this->deselectAll();
            f->capaEditor = m_editorLayer->m_currentLayer;
            m_editorLayer->m_currentLayer = -1;
            ocultarHUD();
        } else if (!activo() && antes) {
            m_editorLayer->m_currentLayer = f->capaEditor;
            for (auto& nodo : f->ocultos) nodo->setVisible(true);
            f->ocultos.clear();
        }
        actualizarTextos();
    }

    void cadaCuadro(float) {
        if (activo()) ocultarHUD();
        aplicarVista();
    }

    // ================= Botones =================
    void alAbrir(CCObject*) { m_fields->panel->setVisible(!m_fields->panel->isVisible()); }
    void alDibujar(CCObject*) { cambiarModo(!m_fields->dibujar, false, false); }
    void alBorrar(CCObject*) { cambiarModo(false, !m_fields->borrar, false); }
    void alBalde(CCObject*) { cambiarModo(false, false, !m_fields->balde); }

    void alGirar(CCObject*) {
        m_fields->horizontal = !m_fields->horizontal;
        acomodar();
    }

    void alCopiar(CCObject*) {
        m_fields->copiando = true;
        aviso("Toca un objeto para copiar su color");
    }

    int siguiente(int v) {
        if (v == 0) return 10;
        if (v == 10) return 25;
        if (v >= 100) return 0;
        return v + 25;
    }

    void alPredictivo(CCObject*) {
        m_fields->predic = m_fields->predic >= 100 ? 0 : m_fields->predic + 25;
        actualizarTextos();
    }

    void alObjetos(CCObject*) {
        static const int lista[] = {0, 5, 10, 20, 40, 80, 150, 300};
        int i = 0;
        while (i < 7 && lista[i] != m_fields->objetos) i++;
        m_fields->objetos = lista[(i + 1) % 8];
        actualizarTextos();
    }

    void alVarRot(CCObject*) { m_fields->varRot = siguiente(m_fields->varRot); actualizarTextos(); }
    void alVarTam(CCObject*) { m_fields->varTam = siguiente(m_fields->varTam); actualizarTextos(); }
    void alMatiz(CCObject*) { m_fields->matiz = siguiente(m_fields->matiz); actualizarTextos(); }
    void alSatur(CCObject*) { m_fields->satur = siguiente(m_fields->satur); actualizarTextos(); }
    void alBrillo(CCObject*) { m_fields->brillo = siguiente(m_fields->brillo); actualizarTextos(); }

    void alCapaMas(CCObject*) {
        m_fields->capa = std::min(m_fields->capa + 1, 98);
        actualizarTextos();
    }

    void alCapaMenos(CCObject*) {
        m_fields->capa = std::max(m_fields->capa - 1, 0);
        actualizarTextos();
    }

    void alColor(CCObject*) {
        auto popup = ColorPickPopup::create(m_fields->color);
        popup->setCallback([this](ccColor4B const& c) {
            ponerColor({c.r, c.g, c.b});
        });
        popup->show();
    }

    void ponerColor(ccColor3B c) {
        m_fields->color = c;
        m_fields->muestra->setColor(c);
    }

    void alFondo(CCObject*) {
        auto popup = ColorPickPopup::create(m_fields->fondo);
        popup->setCallback([this](ccColor4B const& c) {
            ponerFondo({c.r, c.g, c.b});
        });
        popup->show();
    }

    // Canal 1000 = color de fondo del nivel
    void ponerFondo(ccColor3B color) {
        m_fields->fondo = color;
        m_fields->fondoElegido = true;
        auto manager = m_editorLayer->m_effectManager;
        if (auto c = manager->getColorAction(1000)) {
            c->m_color = c->m_fromColor = c->m_toColor = color;
            c->m_duration = 0.f;
            manager->colorActionChanged(c);
            m_editorLayer->m_updateColorSprites = true;
        }
    }

    void alDeshacer(CCObject*) {
        auto f = m_fields.self();
        if (f->historial.empty()) return aviso("Nada para deshacer");
        this->deselectAll();
        for (auto& obj : f->historial.back()) {
            if (m_editorLayer->m_objects->containsObject(obj.data())) {
                m_editorLayer->removeObject(obj.data(), true);
            }
        }
        f->historial.pop_back();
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
        if (id == 1011) base = {255, 255, 255};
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
        ponerColor(colorDe(cercano));
        m_fields->copiando = false;
        aviso("Color copiado");
    }

    // ================= Crear y borrar =================
    float azar() {
        return std::uniform_real_distribution<float>(-1.f, 1.f)(m_fields->azar);
    }

    void pintar(GJSpriteColor* parte, ccHSVValue hsv) {
        if (!parte) return;
        parte->m_colorID = 1011;
        parte->m_hsv = hsv;
        parte->m_usesHSV = true;
    }

    void punto(CCPoint pos, float escala, bool textura) {
        auto f = m_fields.self();
        int tipo = m_selectedObjectIndex > 0 ? m_selectedObjectIndex : 211;
        auto obj = m_editorLayer->createObject(tipo, pos, true);
        if (!obj) return;
        if (textura && f->varTam > 0) {
            // Al 100% va desde un tercio hasta el triple
            escala *= std::pow(3.f, azar() * f->varTam / 100.f);
        }
        obj->updateCustomScaleX(escala);
        obj->updateCustomScaleY(escala);
        obj->setScaleX(escala);
        obj->setScaleY(escala);
        obj->m_scaleX = escala;
        obj->m_scaleY = escala;
        if (textura && f->varRot > 0) obj->setRotation(azar() * 180.f * f->varRot / 100.f);
        obj->m_editorLayer = f->capa;

        auto hsv = rgbAHSV(f->color);
        hsv.h += azar() * 180.f * f->matiz / 100.f;
        hsv.s = std::clamp(hsv.s + azar() * f->satur / 100.f, 0.f, 1.f);
        hsv.v = std::clamp(hsv.v + azar() * 0.6f * f->brillo / 100.f, 0.05f, 1.f);
        while (hsv.h > 180.f) hsv.h -= 360.f;
        while (hsv.h < -180.f) hsv.h += 360.f;
        pintar(obj->m_baseColor, hsv);
        pintar(obj->m_detailColor, hsv);
        if (!f->historial.empty()) f->historial.back().push_back(obj);
    }

    void borrarEn(CCPoint pos) {
        auto f = m_fields.self();
        float radio = std::max(8.f, f->tam * 30.f);
        std::vector<GameObject*> lista;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            if (obj->m_editorLayer != f->capa) continue;
            if (ccpDistance(obj->getPosition(), pos) <= radio) lista.push_back(obj);
        }
        for (auto obj : lista) {
            for (auto& trazo : f->historial) {
                trazo.erase(std::remove_if(trazo.begin(), trazo.end(),
                    [obj](Ref<GameObject> const& r) { return r.data() == obj; }), trazo.end());
            }
            m_editorLayer->removeObject(obj, false);
        }
    }

    // ================= Balde =================
    void rellenar(CCPoint toque) {
        auto f = m_fields.self();
        auto win = CCDirector::get()->getWinSize();
        CCPoint a = enElNivel({0, 0});
        CCPoint b = enElNivel({win.width, win.height});
        float celda = std::clamp(30.f * f->tam, 5.f, 30.f);
        int cols = static_cast<int>((b.x - a.x) / celda) + 1;
        int filas = static_cast<int>((b.y - a.y) / celda) + 1;
        if (cols * filas > 30000) return aviso("Acercate o agranda el pincel");

        std::vector<char> lleno(cols * filas, 0);
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            if (obj->m_editorLayer != f->capa) continue;
            CCPoint p = obj->getPosition();
            float r = 15.f * std::max(std::abs(obj->getScaleX()), std::abs(obj->getScaleY())) + celda * 0.35f;
            int x0 = std::max(0, static_cast<int>((p.x - r - a.x) / celda));
            int x1 = std::min(cols - 1, static_cast<int>((p.x + r - a.x) / celda));
            int y0 = std::max(0, static_cast<int>((p.y - r - a.y) / celda));
            int y1 = std::min(filas - 1, static_cast<int>((p.y + r - a.y) / celda));
            for (int y = y0; y <= y1; y++) {
                for (int x = x0; x <= x1; x++) {
                    CCPoint centro = {a.x + (x + 0.5f) * celda, a.y + (y + 0.5f) * celda};
                    if (ccpDistance(centro, p) <= r) lleno[y * cols + x] = 1;
                }
            }
        }

        int sx = static_cast<int>((toque.x - a.x) / celda);
        int sy = static_cast<int>((toque.y - a.y) / celda);
        if (sx < 0 || sy < 0 || sx >= cols || sy >= filas || lleno[sy * cols + sx]) {
            return aviso("Toca un espacio vacio");
        }
        std::vector<int> pila = {sy * cols + sx};
        std::vector<int> zona;
        lleno[pila[0]] = 1;
        while (!pila.empty()) {
            int i = pila.back();
            pila.pop_back();
            zona.push_back(i);
            int x = i % cols, y = i / cols;
            if (x == 0 || y == 0 || x == cols - 1 || y == filas - 1) {
                return aviso("La zona no esta cerrada");
            }
            for (int v : {i - 1, i + 1, i - cols, i + cols}) {
                if (!lleno[v]) { lleno[v] = 1; pila.push_back(v); }
            }
            if (zona.size() > 2000) return aviso("Zona muy grande: agranda el pincel");
        }
        f->historial.emplace_back();
        for (int i : zona) {
            CCPoint centro = {a.x + (i % cols + 0.5f) * celda, a.y + (i / cols + 0.5f) * celda};
            punto(centro, celda / 30.f * 1.1f, false);
        }
    }

    // ================= Trazo =================
    // Devuelve n puntos repartidos a lo largo del trazo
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

    float medir(std::vector<CCPoint> const& t) {
        float total = 0.f;
        for (size_t i = 1; i < t.size(); i++) total += ccpDistance(t[i - 1], t[i]);
        return total;
    }

    // Trazo predictivo: acerca el trazo a una recta, circulo o curva limpia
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

    void terminarTrazo() {
        auto f = m_fields.self();
        if (f->trazo.empty()) return;
        predecir();
        int n = f->objetos;
        if (n == 0) n = static_cast<int>(medir(f->trazo) / std::max(1.5f, 15.f * f->tam)) + 1;
        n = std::min(n, 1500);
        f->historial.emplace_back();
        for (auto& p : repartir(f->trazo, n)) punto(p, f->tam, true);
    }

    void redibujarVista() {
        auto f = m_fields.self();
        f->vista->clear();
        auto color = ccc4FFromccc3B(f->color);
        color.a = f->opacidad[f->capa];
        for (size_t i = 1; i < f->trazo.size(); i++) {
            f->vista->drawSegment(f->trazo[i - 1], f->trazo[i], 15.f * f->tam, color);
        }
    }

    // ================= Dedos =================
    void reiniciar() {
        auto f = m_fields.self();
        f->trazo.clear();
        if (f->vista) f->vista->clear();
        f->dedo1 = f->dedo2 = f->dedoBarra = nullptr;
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
        if (!activo()) return EditorUI::ccTouchBegan(toque, evento);

        float y = baseBarra();
        if (!f->dedo1 && p.x < 100.f && p.y > y - 15 && p.y < y + 165) {
            f->dedoBarra = toque;
            f->barraActiva = p.x < 52.f ? 1 : 2;
            moverBarra(p.y);
            return true;
        }
        if (!f->dedo1 && !f->gesto) {
            f->dedo1 = toque;
            if (f->borrar) {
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
        if (!activo()) return EditorUI::ccTouchMoved(toque, evento);
        if (toque == f->dedoBarra) return moverBarra(toque->getLocation().y);
        if (f->gesto) {
            if (f->dedo1 && f->dedo2) moverVista(toque);
            return;
        }
        if (toque != f->dedo1) return;
        if (f->borrar) return borrarEn(enElNivel(toque->getLocation()));
        if (!f->dibujar || f->trazo.empty()) return;

        // Estabilizador: mas porcentaje, mas suave
        CCPoint previo = f->trazo.back();
        float seguir = 1.f - 0.8f * f->predic / 100.f;
        CCPoint nuevo = previo + (enElNivel(toque->getLocation()) - previo) * seguir;
        if (ccpDistance(previo, nuevo) < 0.5f) return;
        f->trazo.push_back(nuevo);
        redibujarVista();
    }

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
        if (distAntes > 10.f) {
            this->updateZoom(std::clamp(capa->getScale() * distAhora / distAntes, 0.1f, 4.f));
        }
        capa->setPosition(capa->getPosition() + (ahora + fijo) * 0.5f - capa->convertToWorldSpace(centro));
    }

    void soltar(CCTouch* toque) {
        auto f = m_fields.self();
        if (toque == f->dedoBarra) { f->dedoBarra = nullptr; return; }
        if (toque == f->dedo1) f->dedo1 = nullptr;
        else if (toque == f->dedo2) f->dedo2 = nullptr;
        if (!f->dedo1 && !f->dedo2) reiniciar();
    }

    void ccTouchEnded(CCTouch* toque, CCEvent* evento) {
        auto f = m_fields.self();
        if (toque == f->dedoCopia) { f->dedoCopia = nullptr; return; }
        if (!activo()) return EditorUI::ccTouchEnded(toque, evento);
        if (!f->gesto && toque == f->dedo1) {
            if (f->dibujar) {
                f->trazo.push_back(enElNivel(toque->getLocation()));
                terminarTrazo();
            } else if (f->balde) {
                rellenar(enElNivel(toque->getLocation()));
            }
        }
        soltar(toque);
    }

    void ccTouchCancelled(CCTouch* toque, CCEvent* evento) {
        auto f = m_fields.self();
        if (toque == f->dedoCopia) { f->dedoCopia = nullptr; return; }
        if (!activo()) return EditorUI::ccTouchCancelled(toque, evento);
        soltar(toque);
    }
};

// Despues de que el juego actualiza lo visible, se aplica la opacidad de cada capa
class $modify(MiNivel, LevelEditorLayer) {
    void updateVisibility(float dt) {
        LevelEditorLayer::updateVisibility(dt);
        if (m_editorUI) static_cast<MiEditor*>(m_editorUI)->aplicarVista();
    }
};
