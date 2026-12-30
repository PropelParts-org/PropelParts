#pragma once
#include <game/bases/d_game_com.hpp>
#include <game/bases/d_game_key.hpp>
#include <game/bases/d_yes_no_window.hpp>
#include <game/mLib/m_pad.hpp>

namespace dYesNoLib {

    enum USER_ACTION_e {
        USER_WAIT,
        USER_DENY,
        USER_CONFIRM,
        USER_CANCEL
    };

    // Check button inputs on a single-button OK styled prompt
    USER_ACTION_e singleKeyPress(dYesNoWindow_c *window) {
        if (window->mIsAnimating) {
            return USER_WAIT;
        }
        
        int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

        if (pressed & (WPAD_BUTTON_A | WPAD_BUTTON_2)) {
            window->mHitButton = true;
            return USER_CONFIRM;
        }

        return USER_WAIT;
    }

    // Check button inputs on a yes/no styled prompt
    USER_ACTION_e multiKeyPress(dYesNoWindow_c *window) {
        int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

        // Select the yes/ok button
        if (pressed & WPAD_BUTTON_UP) {
            window->setCursorPos(1);
            return USER_WAIT;
        }

        // Select the no/cancel button
        if (pressed & WPAD_BUTTON_DOWN) {
            window->setCursorPos(0);
            return USER_WAIT;
        }

        // Pick the current option
        if (pressed & (WPAD_BUTTON_A | WPAD_BUTTON_2)) {
            window->mHitButton = true;
            return (window->getCursorPos() != 1) ? USER_CONFIRM : USER_DENY;
        }

        // User cancelled the window
        if (dGameCom::chkCancelButton(0)) {
            window->mCancel = true;
            return USER_CANCEL;
        }

        return USER_WAIT;
    }
};
