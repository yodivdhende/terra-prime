#ifndef CHARACTER_FUNC
#define CHARACTER_FUNC
    #include <Arduino.h>
    /** Load the character at boot, logging to the TFT. False with no network and nothing stored. */
    bool fetchCharacter();
    /**
     * Replaces a character that came from the card with the live one once the network is back: it
     * may have been re-bound since. Call from `loop()`.
     */
    void characterLoop();
    class Character {
    public:
        int id;
        String name;
        /** The character version this device is bound to — what every `api/my` read is about. */
        int versionId;
        String versionName;
    };

    extern Character currentCharacter;
#endif
