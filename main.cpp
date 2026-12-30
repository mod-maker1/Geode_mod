#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

// Стартовые ID блоков для 4 слотов (меняются кнопкой Save в игре)
static constexpr int DEFAULTS[4] = { 1, 83, 90, 116 };

static int getSlot(int i) {
    return static_cast<int>(Mod::get()->getSavedValue<int64_t>(
        fmt::format("slot-{}", i), DEFAULTS[i]));
}

static void applyDesign(EditorUI* ui, int id) {
    auto editor = ui->m_editorLayer;
    auto selected = ui->getSelectedObjects();
    std::string result;
    int changed = 0;

    // Сохраняем все свойства объекта и меняем только ID (ключ "1")
    for (auto obj : CCArrayExt<GameObject*>(selected)) {
        std::string data = obj->getSaveString(editor);
        while (!data.empty() && data.back() == ';') data.pop_back();
        auto parts = utils::string::split(data, ",");

        if (obj->m_objectType == GameObjectType::Solid) {
            for (size_t i = 0; i + 1 < parts.size(); i += 2) {
                if (parts[i] == "1") parts[i + 1] = fmt::format("{}", id);
            }
            changed++;
        }
        for (size_t i = 0; i < parts.size(); i++) {
            if (i) result += ",";
            result += parts[i];
        }
        result += ";";
    }

    if (!changed) {
        Notification::create("Нет выделенных блоков", NotificationIcon::Warning)->show();
        return;
    }

    ui->onDeleteSelected(nullptr);
    auto created = editor->createObjectsFromString(result, false, false);
    ui->selectObjects(created, true);
    ui->updateButtons();
}

class DesignPopup : public geode::Popup {
protected:
    EditorUI* m_ui = nullptr;

    bool init(EditorUI* ui) {
        if (!Popup::init(340.f, 180.f)) return false;
        m_ui = ui;
        this->setTitle("Дизайн блоков");
        this->build();
        return true;
    }

    void build() {
        m_buttonMenu->removeChildByTag(100);
        auto menu = CCMenu::create();
        menu->setTag(100);
        menu->setPosition({0.f, 0.f});
        menu->setContentSize(m_buttonMenu->getContentSize());

        for (int i = 0; i < 4; i++) {
            float x = 55.f + i * 77.f;

            auto preview = GameObject::createWithKey(getSlot(i));
            auto holder = CCNode::create();
            holder->setContentSize({50.f, 50.f});
            preview->setPosition({25.f, 25.f});
            preview->setScale(1.4f);
            holder->addChild(preview);

            auto apply = CCMenuItemSpriteExtra::create(
                holder, this, menu_selector(DesignPopup::onApply));
            apply->setTag(i);
            apply->setPosition({x, 95.f});
            menu->addChild(apply);

            auto saveSpr = ButtonSprite::create("Save");
            saveSpr->setScale(.6f);
            auto save = CCMenuItemSpriteExtra::create(
                saveSpr, this, menu_selector(DesignPopup::onSave));
            save->setTag(i);
            save->setPosition({x, 40.f});
            menu->addChild(save);
        }
        m_buttonMenu->addChild(menu);
    }

    void onApply(CCObject* sender) {
        int id = getSlot(sender->getTag());
        auto ui = m_ui;
        this->onClose(nullptr);
        applyDesign(ui, id);
    }

    void onSave(CCObject* sender) {
        auto selected = m_ui->getSelectedObjects();
        if (!selected || selected->count() == 0) return;
        auto obj = static_cast<GameObject*>(selected->objectAtIndex(0));
        if (obj->m_objectType != GameObjectType::Solid) {
            Notification::create("Это не блок", NotificationIcon::Warning)->show();
            return;
        }
        Mod::get()->setSavedValue<int64_t>(
            fmt::format("slot-{}", sender->getTag()), obj->m_objectID);
        // Перерисуем окно в следующем кадре, чтобы не удалить нажатую кнопку
        Loader::get()->queueInMainThread([self = Ref(this)] { self->build(); });
    }

public:
    static DesignPopup* create(EditorUI* ui) {
        auto popup = new DesignPopup;
        if (popup->init(ui)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

class $modify(DesignEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;

        auto spr = ButtonSprite::create("Design");
        spr->setScale(.6f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(DesignEditorUI::onDesign));

        auto menu = CCMenu::create();
        menu->setID("design-menu"_spr);
        menu->setPosition({40.f, CCDirector::get()->getWinSize().height / 2 + 30.f});
        menu->addChild(btn);
        this->addChild(menu, 10);
        return true;
    }

    void onDesign(CCObject*) {
        DesignPopup::create(this)->show();
    }
};
