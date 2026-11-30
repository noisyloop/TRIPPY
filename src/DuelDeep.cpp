#include "DialogueData.h"

using K = DuelRound::Kind;

void addDeepDuels(std::unordered_map<std::string, DuelScript>& d) {
    d["boss_prism_warden"] = DuelScript{
        "THE PRISM WARDEN", "dream_lydian",
        "I SPLIT LIGHT FOR A LIVING. YOU ARRIVE CARRYING FOUR OF IT. LET US SEE WHICH COLOUR YOU ARE WHEN "
        "YOU STOP HIDING IN THE WHITE.",
        {
            {K::Talk, "WHAT IS THE COLOUR OF LOOKING?",
             {{"The colour of whatever's looked at.", 30, "YES. THE EYE IS A MIRROR WITH MANNERS."},
              {"Clear.", 15, "CLEAR IS ALL OF THEM, WAITING POLITELY."},
              {"Beige.", -15, "BEIGE IS WHAT WHITE BECOMES WHEN IT IS EMBARRASSED."}}, 0, 0, "", ""},
            {K::Echo, "REPEAT THE SPECTRUM. IN ORDER. ALL OF IT.", {}, 5, 25,
             "A RAINBOW WITH NOTHING TO PROVE. DELIGHTFUL.",
             "A BLUE IN THE WRONG PLACE. IT IS FINE. IT IS ALSO MY FAVOURITE."},
            {K::Talk, "WHERE DOES A COLOUR GO WHEN NOBODY LOOKS?",
             {{"Into the next one.", 30, "ALWAYS INTO THE NEXT. THAT IS WHY IT IS A WHEEL."},
              {"Home.", 20, "HOME IS A WAVELENGTH. I AM TOUCHED."},
              {"Nowhere. It ends.", -10, "ENDING IS JUST DARK DOING ITS NOBLE WORK."}}, 0, 0, "", ""},
            {K::Beat, "FLASH WITH THE PULSE. ONE SIGNAL, ONE SKY.", {}, 8, 25,
             "THE ROOM IS ABLAZE IN THE GOOD WAY.",
             "OFF THE BEAT. THE LIGHT PUT ITS COAT ON AND LEFT."},
            {K::Talk, "WILL YOU TAKE THE AURORA WITH YOU WHEN YOU GO?",
             {{"I'll carry it for a while.", 35, "FOR A WHILE IS ENOUGH. THAT IS HOW LIGHT TRAVELS."},
              {"Only if it wants to come.", 25, "IT WANTS. IT HAS ALWAYS WANTED. THAT IS WHAT AURORA MEANS."},
              {"No thanks.", -10, "ODD. BUT I RESPECT THE CHOICE TO BE A LITTLE DARKER."}}, 0, 0, "", ""},
        },
        "YOU ARE SPECTRUM. THE GATE IS OPEN. TAKE THE AURORA; IT WILL FOLLOW YOU HOME AND MAKE THE WORLD A LITTLE "
        "MORE LIKE THIS ONE. THE PARTY IS NORTH.",
        "bottled_aurora", "",
    };
}
