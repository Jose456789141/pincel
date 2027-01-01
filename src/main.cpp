#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

class $modify(MiEditor, EditorUI) {
    struct Fields {
        bool activo = false;
        CCPoint ultimo;
    };

    // Se ejecuta al abrir el editor: crea el boton
    bool init(LevelEditorLayer* capa) {
        if (!EditorUI::init(capa)) return false;

        auto sprite = ButtonSprite::create("Dibujar");
        sprite->setScale(0.6f);
        auto boton = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(MiEditor::alTocarBoton));
        auto menu = CCMenu::create();
        menu->addChild(boton);
        auto pantalla = CCDirector::get()->getWinSize();
        menu->setPosition({pantalla.width / 2, pantalla.height - 60});
        this->addChild(menu, 100);
        return true;
    }

    // Prende y apaga el modo dibujo
    void alTocarBoton(CCObject*) {
        m_fields->activo = !m_fields->activo;
        Notification::create(
            m_fields->activo ? "Dibujo activado" : "Dibujo desactivado")->show();
    }

    // Convierte la posicion del dedo en posicion del nivel
    CCPoint enElNivel(CCTouch* toque) {
        return m_editorLayer->m_objectLayer->convertToNodeSpace(toque->getLocation());
    }

    // Pone un bloque chiquito
    void punto(CCPoint pos) {
        auto obj = m_editorLayer->createObject(211, pos, false);
        if (!obj) return;
        obj->updateCustomScaleX(0.2f);
        obj->updateCustomScaleY(0.2f);
    }

    // El dedo toca la pantalla
    bool ccTouchBegan(CCTouch* toque, CCEvent* evento) {
        if (!m_fields->activo) return EditorUI::ccTouchBegan(toque, evento);
        m_fields->ultimo = enElNivel(toque);
        punto(m_fields->ultimo);
        return true;
    }

    // El dedo se mueve: rellena la linea con bloques
    void ccTouchMoved(CCTouch* toque, CCEvent* evento) {
        if (!m_fields->activo) return EditorUI::ccTouchMoved(toque, evento);
        CCPoint actual = enElNivel(toque);
        CCPoint inicio = m_fields->ultimo;
        float distancia = ccpDistance(inicio, actual);
        float paso = 5.f;
        if (distancia < paso) return;
        int cantidad = static_cast<int>(distancia / paso);
        for (int i = 1; i <= cantidad; i++) {
            float t = static_cast<float>(i) / cantidad;
            punto(ccp(inicio.x + (actual.x - inicio.x) * t,
                      inicio.y + (actual.y - inicio.y) * t));
        }
        m_fields->ultimo = actual;
    }

    // El dedo se levanta
    void ccTouchEnded(CCTouch* toque, CCEvent* evento) {
        if (!m_fields->activo) EditorUI::ccTouchEnded(toque, evento);
    }
};
