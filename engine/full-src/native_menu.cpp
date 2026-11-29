#include "native_menu.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace hp1native {
namespace {

constexpr int kEscape = 0x1B;
constexpr int kReturn = 0x0D;
constexpr int kUp = 0x26;
constexpr int kDown = 0x28;
constexpr int kLeft = 0x25;
constexpr int kRight = 0x27;
constexpr std::array<int, 5> kWidths = {1280, 1600, 1920, 2560, 1024};
constexpr std::array<int, 5> kHeights = {720, 900, 1080, 1440, 768};
constexpr std::array<int, 7> kFrameLimits = {0, 30, 60, 120, 144, 165, 240};

std::u16string number_text(int value) {
    const std::string ascii = std::to_string(value);
    return std::u16string(ascii.begin(), ascii.end());
}

std::u16string key_name(int key) {
    if (key >= 'A' && key <= 'Z') {
        return std::u16string(1, static_cast<char16_t>(key));
    }
    if (key >= '0' && key <= '9') {
        return std::u16string(1, static_cast<char16_t>(key));
    }
    if (key >= 0x70 && key <= 0x7B) {
        return u"F" + number_text(key - 0x6F);
    }
    switch (key) {
    case 0x08: return u"Backspace";
    case 0x09: return u"Tab";
    case 0x0D: return u"Enter";
    case 0x1B: return u"Esc";
    case 0x20: return u"Space";
    case 0x21: return u"Page Up";
    case 0x22: return u"Page Down";
    case 0x23: return u"End";
    case 0x24: return u"Home";
    case 0x25: return u"Left";
    case 0x26: return u"Up";
    case 0x27: return u"Right";
    case 0x28: return u"Down";
    case 0x2D: return u"Insert";
    case 0x2E: return u"Delete";
    default: return u"VK " + number_text(key);
    }
}

std::u16string binding_text(const std::u16string& label, int key) {
    return label + u": " + key_name(key);
}

void next_enabled_row(const std::vector<MenuRow>& rows, int& selected, int direction) {
    if (rows.empty()) {
        selected = 0;
        return;
    }
    const int count = static_cast<int>(rows.size());
    int candidate = selected;
    for (int i = 0; i < count; ++i) {
        candidate = (candidate + direction + count) % count;
        if (rows[static_cast<std::size_t>(candidate)].enabled) {
            selected = candidate;
            return;
        }
    }
}

int matching_index(const std::array<int, 5>& values, int value) {
    const auto found = std::find(values.begin(), values.end(), value);
    return found == values.end() ? -1 : static_cast<int>(found - values.begin());
}

int matching_fps_index(int value) {
    const auto found = std::find(kFrameLimits.begin(), kFrameLimits.end(), value);
    return found == kFrameLimits.end() ? -1 : static_cast<int>(found - kFrameLimits.begin());
}

std::u16string fps_text(int value) {
    return value == 0 ? u"Без ограничения" : number_text(value);
}

std::u16string sensitivity_text(float value) {
    const int milli = static_cast<int>(std::lround(value * 1000.0f));
    return number_text(milli / 1000) + u"," +
           std::u16string{static_cast<char16_t>(u'0' + (milli / 100) % 10),
                          static_cast<char16_t>(u'0' + (milli / 10) % 10),
                          static_cast<char16_t>(u'0' + milli % 10)};
}

} // namespace

bool NativeMenu::active() const {
    return screen != MenuScreen::Hidden;
}

void NativeMenu::open_main(const UserPreferences& preferences) {
    screen = MenuScreen::Main;
    selected = 0;
    pending = MenuCommand::None;
    notice.clear();
    rebinding_row_ = -1;
    draft = preferences;
    applied_preferences_ = preferences;
}

void NativeMenu::open_pause(const UserPreferences& preferences) {
    screen = MenuScreen::Pause;
    selected = 0;
    pending = MenuCommand::None;
    notice.clear();
    rebinding_row_ = -1;
    draft = preferences;
    applied_preferences_ = preferences;
}

void NativeMenu::cancel_settings() {
    draft = applied_preferences_;
    notice.clear();
    rebinding_row_ = -1;
    screen = settings_return_screen_;
    selected = 0;
}

void NativeMenu::key(int virtual_key) {
    if (screen == MenuScreen::Hidden) {
        return;
    }
    if (screen == MenuScreen::Controls && rebinding_row_ >= 0) {
        if (virtual_key == kEscape) {
            rebinding_row_ = -1;
            notice = u"Назначение клавиши отменено";
        } else {
            finish_rebinding(virtual_key);
        }
        return;
    }
    switch (virtual_key) {
    case kUp:
        next_enabled_row(rows(), selected, -1);
        break;
    case kDown:
        next_enabled_row(rows(), selected, 1);
        break;
    case kLeft:
        adjust_selected(-1);
        break;
    case kRight:
        adjust_selected(1);
        break;
    case kReturn:
        activate(selected);
        break;
    case kEscape:
        switch (screen) {
        case MenuScreen::Main:
        case MenuScreen::Pause:
            screen = MenuScreen::Hidden;
            selected = 0;
            break;
        case MenuScreen::Settings:
            cancel_settings();
            break;
        case MenuScreen::Display:
        case MenuScreen::Controls:
            screen = MenuScreen::Settings;
            selected = 0;
            notice.clear();
            break;
        case MenuScreen::ConfirmVideo:
            pending = MenuCommand::RevertVideo;
            screen = confirmation_return_screen_;
            selected = 0;
            break;
        case MenuScreen::Hidden:
            break;
        }
        break;
    default:
        break;
    }
}

void NativeMenu::activate(int row) {
    const std::vector<MenuRow> visible = rows();
    if (row < 0 || row >= static_cast<int>(visible.size()) ||
        !visible[static_cast<std::size_t>(row)].enabled) {
        return;
    }
    selected = row;
    switch (screen) {
    case MenuScreen::Hidden:
        break;
    case MenuScreen::Main:
        switch (row) {
        case 0: pending = MenuCommand::NewGame; screen = MenuScreen::Hidden; break;
        case 1: pending = MenuCommand::ContinueCheckpoint; screen = MenuScreen::Hidden; break;
        case 2: pending = MenuCommand::LoadCheckpoint; screen = MenuScreen::Hidden; break;
        case 3: settings_return_screen_ = MenuScreen::Main; screen = MenuScreen::Settings; selected = 0; break;
        case 4: pending = MenuCommand::Exit; screen = MenuScreen::Hidden; break;
        default: break;
        }
        break;
    case MenuScreen::Pause:
        switch (row) {
        case 0: screen = MenuScreen::Hidden; break; // Resume is represented by closing the pause menu.
        case 1: settings_return_screen_ = MenuScreen::Pause; screen = MenuScreen::Settings; selected = 0; break;
        case 2: pending = MenuCommand::SaveCheckpoint; break;
        case 3: pending = MenuCommand::LoadCheckpoint; screen = MenuScreen::Hidden; break;
        case 4: pending = MenuCommand::MainMenu; break;
        case 5: pending = MenuCommand::Exit; screen = MenuScreen::Hidden; break;
        default: break;
        }
        break;
    case MenuScreen::Settings:
        switch (row) {
        case 0: screen = MenuScreen::Display; selected = 0; notice.clear(); break;
        case 1: screen = MenuScreen::Controls; selected = 0; notice.clear(); break;
        case 2: pending = MenuCommand::ApplyPreferences; break;
        case 3: cancel_settings(); break;
        case 4: draft = UserPreferences{}; notice = u"Установлены значения по умолчанию"; break;
        default: break;
        }
        break;
    case MenuScreen::Display:
        if (row == 4) {
            screen = MenuScreen::Settings;
            selected = 0;
            notice.clear();
        } else {
            adjust_selected(1);
        }
        break;
    case MenuScreen::Controls:
        if (row == 0) {
            adjust_selected(1);
        } else if (row == 1) {
            draft.invert_y = !draft.invert_y;
        } else if (row >= 2 && row <= 8) {
            rebinding_row_ = row - 2;
            notice = u"Нажмите новую клавишу; Esc отменяет";
        } else if (row == 9) {
            screen = MenuScreen::Settings;
            selected = 0;
            notice.clear();
        }
        break;
    case MenuScreen::ConfirmVideo:
        if (row == 0) {
            pending = MenuCommand::ConfirmVideo;
        } else if (row == 1) {
            pending = MenuCommand::RevertVideo;
            screen = confirmation_return_screen_;
            selected = 0;
        }
        break;
    }
}

void NativeMenu::hover(int row) {
    const std::vector<MenuRow> visible = rows();
    if (row >= 0 && row < static_cast<int>(visible.size()) &&
        visible[static_cast<std::size_t>(row)].enabled) {
        selected = row;
    }
}

std::vector<MenuRow> NativeMenu::rows() const {
    switch (screen) {
    case MenuScreen::Hidden:
        return {};
    case MenuScreen::Main:
        return {{u"Новая игра", true},
                {u"Продолжить", checkpoint_available},
                {u"Загрузить контрольную точку", checkpoint_available},
                {u"Настройки", true},
                {u"Выход", true}};
    case MenuScreen::Pause:
        return {{u"Продолжить игру", true},
                {u"Настройки", true},
                {u"Сохранить контрольную точку", save_allowed},
                {u"Загрузить контрольную точку", checkpoint_available},
                {u"В главное меню", true},
                {u"Выход", true}};
    case MenuScreen::Settings:
        return {{u"Изображение", true},
                {u"Управление", true},
                {u"Применить", true},
                {u"Отмена", true},
                {u"По умолчанию", true}};
    case MenuScreen::Display: {
        std::u16string resolution = (draft.window_mode==WindowMode::Borderless?u"Размер оконного режима: ":u"Разрешение: ") + number_text(draft.width) + u"×" + number_text(draft.height);
        std::u16string mode = draft.window_mode == WindowMode::Windowed
                                  ? u"Режим окна: Оконный"
                                  : u"Режим окна: Без рамки";
        std::u16string fps = u"Ограничение кадров: " + fps_text(draft.fps_limit);
        return {{resolution, true},
                {mode, true},
                {std::u16string(u"Вертикальная синхронизация: ") + (draft.vsync ? u"Вкл." : u"Выкл."), true},
                {fps, true},
                {u"Назад", true}};
    }
    case MenuScreen::Controls:
        return {{u"Чувствительность мыши: " + sensitivity_text(draft.mouse_sensitivity), true},
                {std::u16string(u"Инверсия по вертикали: ") + (draft.invert_y ? u"Вкл." : u"Выкл."), true},
                {binding_text(u"Вперёд", draft.move_forward), true},
                {binding_text(u"Назад", draft.move_back), true},
                {binding_text(u"Влево", draft.move_left), true},
                {binding_text(u"Вправо", draft.move_right), true},
                {binding_text(u"Пауза", draft.pause), true},
                {binding_text(u"Быстрое сохранение", draft.quick_save), true},
                {binding_text(u"Быстрая загрузка", draft.quick_load), true},
                {u"Назад", true}};
    case MenuScreen::ConfirmVideo:
        return {{u"Оставить изменения", true}, {u"Вернуть прежние настройки", true}};
    }
    return {};
}

std::u16string NativeMenu::title() const {
    switch (screen) {
    case MenuScreen::Hidden: return {};
    case MenuScreen::Main: return u"Гарри Поттер и философский камень";
    case MenuScreen::Pause: return u"Пауза";
    case MenuScreen::Settings: return u"Настройки";
    case MenuScreen::Display: return u"Изображение";
    case MenuScreen::Controls: return u"Управление";
    case MenuScreen::ConfirmVideo: return u"Сохранить настройки изображения?";
    }
    return {};
}

MenuCommand NativeMenu::take_command() {
    const MenuCommand command = pending;
    pending = MenuCommand::None;
    return command;
}

void NativeMenu::set_applied_preferences(const UserPreferences& preferences) {
    applied_preferences_ = preferences;
    draft = preferences;
    if (screen == MenuScreen::ConfirmVideo) {
        screen = confirmation_return_screen_;
        selected = 0;
    }
    notice.clear();
}

void NativeMenu::begin_video_confirmation() {
    confirmation_return_screen_ = screen == MenuScreen::ConfirmVideo ? MenuScreen::Settings : screen;
    screen = MenuScreen::ConfirmVideo;
    selected = 0;
    pending = MenuCommand::None;
    notice.clear();
}

void NativeMenu::adjust_selected(int direction) {
    if (direction == 0) {
        return;
    }
    if (screen == MenuScreen::Display) {
        switch (selected) {
        case 0: {
            int index = matching_index(kWidths, draft.width);
            if (index < 0) {
                index = direction > 0 ? -1 : 0;
            }
            index = (index + direction + static_cast<int>(kWidths.size())) % static_cast<int>(kWidths.size());
            draft.width = kWidths[static_cast<std::size_t>(index)];
            draft.height = kHeights[static_cast<std::size_t>(index)];
            break;
        }
        case 1:
            draft.window_mode = draft.window_mode == WindowMode::Windowed
                                    ? WindowMode::Borderless
                                    : WindowMode::Windowed;
            break;
        case 2:
            draft.vsync = !draft.vsync;
            break;
        case 3: {
            int index = matching_fps_index(draft.fps_limit);
            if (index < 0) {
                index = direction > 0 ? -1 : 0;
            }
            index = (index + direction + static_cast<int>(kFrameLimits.size())) % static_cast<int>(kFrameLimits.size());
            draft.fps_limit = kFrameLimits[static_cast<std::size_t>(index)];
            break;
        }
        default:
            break;
        }
        return;
    }
    if (screen == MenuScreen::Controls) {
        if (selected == 0) {
            int milli = static_cast<int>(std::lround(draft.mouse_sensitivity * 1000.0f));
            milli = std::clamp(milli + direction, 1, 20);
            draft.mouse_sensitivity = static_cast<float>(milli) / 1000.0f;
        } else if (selected == 1) {
            draft.invert_y = !draft.invert_y;
        }
    }
}

void NativeMenu::finish_rebinding(int virtual_key) {
    UserPreferences candidate = draft;
    switch (rebinding_row_) {
    case 0: candidate.move_forward = virtual_key; break;
    case 1: candidate.move_back = virtual_key; break;
    case 2: candidate.move_left = virtual_key; break;
    case 3: candidate.move_right = virtual_key; break;
    case 4: candidate.pause = virtual_key; break;
    case 5: candidate.quick_save = virtual_key; break;
    case 6: candidate.quick_load = virtual_key; break;
    default:
        rebinding_row_ = -1;
        return;
    }

    std::string validation_error;
    if (!validate_user_preferences(candidate, validation_error)) {
        const std::array<int, 7> current = {draft.move_forward, draft.move_back, draft.move_left,
                                            draft.move_right, draft.pause, draft.quick_save,
                                            draft.quick_load};
        bool conflict = false;
        for (std::size_t i = 0; i < current.size(); ++i) {
            if (static_cast<int>(i) != rebinding_row_ && current[i] == virtual_key) {
                conflict = true;
                break;
            }
        }
        notice = conflict ? u"Эта клавиша уже назначена" : u"Эта клавиша не поддерживается";
        return;
    }

    draft = candidate;
    rebinding_row_ = -1;
    notice = u"Клавиша назначена: " + key_name(virtual_key);
}

} // namespace hp1native
