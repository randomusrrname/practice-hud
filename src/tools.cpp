// Frame stepper: congela el juego y avanza paso a paso con botones en pantalla.
// (El StartPos switcher no hace falta: GD 2.2091 ya trae uno en el menu de pausa.)

#include "common.hpp"

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>

using namespace geode::prelude;

namespace {
    int s_pending = 0; // ticks que se ejecutaran en el proximo update
}

class StepperNode : public CCNode {
protected:
    CCMenu* m_menu = nullptr;

    bool init() override {
        if (!CCNode::init()) return false;

        auto win = CCDirector::get()->getWinSize();
        m_menu = CCMenu::create();
        m_menu->setPosition({0.f, 0.f});
        this->addChild(m_menu);

        auto one = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto many = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
        if (!one || !many) return false;
        one->setFlipX(true);
        many->setFlipX(true);
        one->setOpacity(190);
        many->setOpacity(190);

        auto b1 = CCMenuItemSpriteExtra::create(one, this, menu_selector(StepperNode::onStep));
        b1->setTag(1);
        b1->setPosition({win.width - 70.f, 38.f});
        auto b2 = CCMenuItemSpriteExtra::create(many, this, menu_selector(StepperNode::onStep));
        b2->setTag(4);
        b2->setPosition({win.width - 30.f, 38.f});
        m_menu->addChild(b1);
        m_menu->addChild(b2);

        this->scheduleUpdate();
        return true;
    }

    void onStep(CCObject* sender) {
        int mult = static_cast<int>(static_cast<CCNode*>(sender)->getTag());
        int ticks = std::max(1, static_cast<int>(phud::num("stepper-ticks")));
        s_pending += ticks * mult;
    }

public:
    static StepperNode* create() {
        auto ret = new StepperNode();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void update(float) override {
        this->setVisible(phud::on("frame-stepper"));
    }
};

class $modify(PhudStepBase, GJBaseGameLayer) {
    void update(float dt) {
        auto pl = PlayLayer::get();
        bool usable = phud::on("frame-stepper") && pl
            && static_cast<GJBaseGameLayer*>(pl) == this
            && !pl->m_isPaused && !pl->m_hasCompletedLevel && pl->m_started
            && m_player1 && !m_player1->m_isDead;

        if (usable) {
            if (s_pending > 0) {
                dt = static_cast<float>(s_pending) / 240.f; // el juego corre a 240 ticks por segundo
                s_pending = 0;
                phud::g_tripped = true;
            } else {
                dt = 0.f;
            }
        } else {
            s_pending = 0;
        }
        GJBaseGameLayer::update(dt);
    }
};

class $modify(PhudStepLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        s_pending = 0;
        if (m_uiLayer) {
            if (auto node = StepperNode::create()) {
                node->setID("frame-stepper"_spr);
                m_uiLayer->addChild(node, 1001);
            }
        }
        return true;
    }
};
