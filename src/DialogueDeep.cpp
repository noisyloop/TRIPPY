#include <initializer_list>

#include "DialogueData.h"

namespace {

using Lines = std::initializer_list<const char*>;

// A plain chain of lines said in order; repeat visits get `again`. `metFlag` is set on the first
// line (so it doubles as the "already met" marker). `endFlag` / `endItem` fire on the last line.
DialogueTree chain(const char* who, Lines lines, const char* again, const char* metFlag,
                   const char* endFlag = "", const char* endItem = "") {
    DialogueTree tree;
    int i = 0;
    const int n = static_cast<int>(lines.size());
    for (const char* line : lines) {
        DialogueNode node;
        node.speaker = who;
        node.text = line;
        node.next = (i + 1 < n) ? i + 1 : -1;
        if (i == 0) node.setFlag = metFlag;
        if (i == n - 1) {
            if (*endFlag) node.setFlag = endFlag;
            node.giveItem = endItem;
        }
        tree.nodes.push_back(std::move(node));
        ++i;
    }
    if (*again) {
        tree.nodes.push_back({who, again, -1, {}, "", ""});
        tree.altFlag = *endFlag ? endFlag : metFlag;  // a talk is "done" once its last line was shown
        tree.altStart = n;
    }
    return tree;
}

// One question with two answers, each leading to its own reply.
DialogueTree ask(const char* who, const char* opener, const char* qA, const char* replyA,
                 const char* qB, const char* replyB, const char* again, const char* metFlag) {
    DialogueTree tree;
    tree.nodes.push_back({who, opener, -1, {{qA, 1}, {qB, 2}}, metFlag, ""});
    tree.nodes.push_back({who, replyA, -1, {}, "", ""});
    tree.nodes.push_back({who, replyB, -1, {}, "", ""});
    tree.nodes.push_back({who, again, -1, {{qA, 1}, {qB, 2}}, "", ""});
    tree.altFlag = metFlag;
    tree.altStart = 3;
    return tree;
}

}  // namespace

void addDeepDialogue(std::unordered_map<std::string, DialogueTree>& t) {
    // --- Blink Canal -------------------------------------------------------------
    t["npc_cow_canal"] = chain("CANAL COW",
        {"Moo. The river goes round because it's *shy of the sea*.",
         "I stand here so the current has something to be ~polite~ about."},
        "Still going round? Good. That's the whole trick.", "met_cow_canal");
    t["npc_ferry_eye"] = ask("THE FERRY EYE",
        "Rowing is just looking really hard in one direction. Where to, visitor?",
        "East, to the Observatory.", "Then step into the ring and *let go*. It delivers you to yourself, eventually. "
                                     "A lens is waiting in the dome. It's the one that looks back.",
        "Around forever.", "Lovely. Nobody ever wants that. Take the current round again; I'll pretend I rowed.",
        "Ring's still warm. Step in, step out, nobody's counting but me.", "met_ferry_eye");
    t["npc_canal_blinker"] = chain("A BLINKER",
        {"^blink.^ Oh! The river just winked at you. That's how you know it likes you.",
         "I blink in the rhythm of the tide. The tide blinks in mine. We are quite tired."},
        "^blink blink.^ Still here.", "met_blinker");

    // --- Iris Observatory --------------------------------------------------------
    t["npc_eye_astronomer"] = ask("THE ASTRONOMER",
        "I've mapped nine thousand skies and every one was a ~reflection~. Ask me something.",
        "What are you looking at?", "You. For a very long time. You're the only star that waves back.",
        "Where's the lens?", "In the middle of the mirror. Four warps ring it, and each is a different way of "
                              "arriving. Take the *Iris Lens*. Tell it I said hello.",
        "The sky is still you. It's been you the whole time.", "met_astronomer");
    t["npc_iris_apprentice"] = chain("THE APPRENTICE",
        {"I am learning to see. It's mostly learning to *stop*.",
         "The Astronomer says if you look at a thing long enough, it looks politely away."},
        "Don't look at me. I'm busy being looked at.", "met_apprentice");
    t["npc_telescope_eye"] = chain("TELESCOPE",
        {"I am one very long eye with a very small opinion.",
         "^Fwip.^ I just saw the back of your head. You look *thoughtful*."},
        "Focusing. ...Still you.", "met_telescope");

    // --- Mycelium Web ------------------------------------------------------------
    t["npc_mycelium_oracle"] = ask("THE ORACLE (ROOT)",
        "We do not speak. We *exchange*. Here -- have a sentence: ~nothing is lost, only moved underground.~",
        "What is the web?", "The cathedral's other half. What you see above, we are below. "
                            "At the centre the threads meet in one thread. Pull gently.",
        "How do I get there?", "The warps. They are threads that stopped pretending to be tiles. "
                               "Follow the pale ones. The centre pays well in *Mycelial Thread*.",
        "We have already told the whole forest you're here.", "met_oracle_root");
    t["npc_spore_whisperer"] = chain("SPORE WHISPERER",
        {"psst. psst. the secret is: there is no secret, only more underground.",
         "I tell everyone that. They all think it's about them. It is."},
        "psst. you again. the soil remembers.", "met_whisperer");

    // --- Spore Market ------------------------------------------------------------
    t["npc_spore_vendor"] = chain("SPORE VENDOR",
        {"Fresh spores! Guaranteed to become something by Thursday.",
         "I take payment in memories. Not yours -- the ones you're about to have."},
        "Come back after Thursday. Everything's different on Thursday.", "met_spore_vendor");
    t["npc_book_vendor"] = chain("BOOK VENDOR",
        {"These books are all one book. It keeps changing its mind about the ending.",
         "Page forty-two is just the word *yes* in forty-two languages. I recommend it."},
        "Don't skip ahead. The ending is also a market.", "met_book_vendor");
    t["npc_jelly_vendor"] = chain("JELLY VENDOR",
        {"Jam made of jelly made of jam. Recursive. Spreadable. ~Delicious.~",
         "Every jar is slightly more itself than the last."},
        "Taste test? It tastes like a feeling you had once at a window.", "met_jelly_vendor");
    t["npc_clock_vendor"] = chain("CLOCK VENDOR",
        {"Clocks, sold by the minute and the *almost*. This one is ten past a Tuesday that never came.",
         "No refunds. Time does not do refunds. It does *rebates*, later."},
        "Ah. You're back. It's still Tuesday. Probably.", "met_clock_vendor");
    t["npc_eye_vendor"] = chain("EYE VENDOR",
        {"Spare eyes! For when the ones you have have seen enough.",
         "Try one on. ...Oh, that one sees *tomorrow*. Don't tell it which."},
        "I'm all out of yesterdays. Plenty of now.", "met_eye_vendor");
    t["npc_myco_elder"] = ask("THE ELDER",
        "Sit. The market will make a place for you. The Choir, the Customs, the Weight -- you carried them well.",
        "Is there more?", "Past the lost things, a gate. It opens for four lights: an Iris Lens, a Mycelial Thread, "
                          "a Static Halo and a Golden Token. Gather them, and the Warden will weigh your colours.",
        "What's at the gate?", "A party, they say. I only know it's loud and that the host has been *waiting*. "
                               "Hosts always have.",
        "Four lights. A gate. A party. Go on.", "met_elder");

    // --- Channel Surf ------------------------------------------------------------
    t["npc_channel_hermit"] = chain("CHANNEL HERMIT",
        {"I live between stations. It's very ^quiet^ if you listen to the loud.",
         "East lane, west lane, east lane, west... The trick is to hold still and let the lane do the walking."},
        "The lanes are fine today. Static is warm.", "met_hermit");
    t["npc_static_surfer"] = chain("STATIC SURFER",
        {"Wave's coming, wave's gone, ride it, bro. Frequency is just a long wave you're standing on.",
         "East end's a roof with the best view in the dial."},
        "Hang a frequency. Wipe out gently.", "met_static_surfer");
    t["npc_test_card_tv"] = chain("TEST CARD",
        {"^bzzt.^ We interrupt this dream for a short *test of the emergency belonging system*.",
         "If this had been a real emergency, you would have been given *more colours*. ...Stand by.",
         "...This has been a test. You passed it by being here."},
        "Please stand by. We are experiencing *wonderful* difficulties.", "met_test_card");
    t["npc_antenna_cow"] = chain("ANTENNA COW",
        {"Mooooo-oooo-ooo-ooo. That's Morse for *good evening*.",
         "I get seventeen channels and all of them are the moon."},
        "Mooooo. (Still the moon.)", "met_antenna_cow");
    t["npc_antenna_monk"] = ask("THE ANTENNA MONK",
        "I have listened to the end of the broadcast day for twenty years. It still hasn't ended. That's the *good news*.",
        "What does it say?", "Mostly *hello*, in sine waves. Once, very late, it said your name. The halo is on the ledge, "
                             "in the middle of the mirror. Don't fall off the sky.",
        "What happens at the end?", "The signal goes to snow. The snow is also a signal. It's *always* a signal.",
        "Still tuning. ^Shhhh^.", "met_antenna_monk");

    // --- Drowned Arcade ----------------------------------------------------------
    t["npc_pinball_jelly"] = chain("PINBALL JELLY",
        {"Bumper! Bumper! Bumper! Ahh, you caught me mid-*multiball*.",
         "I'm the ball AND the flipper. It's very emotional."},
        "Tilt! ...Oh no. Oh, it's fine. It's fine.", "met_pinball_jelly");
    t["npc_claw_cow"] = chain("CLAW COW",
        {"Moo. I'm the prize. I'm also the claw. It's a very *fulfilling* career.",
         "Grab for a thing, get a different thing. That's the *claw philosophy*."},
        "Insert coin. Receive *cow*.", "met_claw_cow");
    t["npc_arcade_ghost"] = ask("THE ARCADE GHOST",
        "Still on level nine. I've been on level nine since the arcade sank. It's a very good level nine.",
        "How do I go deeper?", "Through the west door. A piano the size of a trench. The black keys are holes. "
                               "Walk the white. And *don't* hum.",
        "Why do you stay?", "High score. It's mine. It's also yours, if you stop trying to beat it.",
        "Press start. I'll wait. I have all the time the arcade has.", "met_arcade_ghost");

    // --- Abyssal Piano -----------------------------------------------------------
    t["npc_whale_pianist"] = ask("THE WHALE",
        "~mmmmmm.~ I play the note you were about to hum. I play it very low so it gets to you slowly.",
        "Why a piano?", "A piano has eighty-eight doors. I only ever use one. It's the one that opens into you.",
        "Can I have the golden thing?", "The Token is at the far end of the keys. Keep to the white and the weather will leave you alone.",
        "~hmmmmm.~ (that's the end of the song and the start of the next)", "met_whale");
    t["npc_piano_clock"] = chain("THE PIANO CLOCK",
        {"I keep time for the whale. She plays in rubato. I run a little ^slow^ to make her feel fast.",
         "Between you and me, I've never once been on time and it's been wonderful."},
        "Tick. ...Tock. ...Maybe.", "met_piano_clock");

    // --- Fractal Attic -----------------------------------------------------------
    t["npc_dust_god"] = ask("THE DUST GOD",
        "I am every mote that ever settled. I keep the inventory, and the inventory is also an attic.",
        "Anything good in here?", "Always. Take the *Glow Worm Jar* by the north wall. Every room will hum with little lights, "
                                  "even the ones that insist on being dark.",
        "Who are you?", "What's left when you stop dusting. Ask me again after you've settled.",
        "A jar of glow worms. The north wall. They've been waiting to be *seen*.", "met_dust_god");
    t["npc_attic_book"] = chain("A BOOK THAT IS AN ATTIC",
        {"I contain a smaller version of myself, which contains a smaller version, and so on, ^all the way down^.",
         "The last page is a closer look at the first. Don't worry about the middle."},
        "Page one. Again. It gets better each time it's the same.", "met_attic_book");
    t["npc_cow_attic"] = chain("ATTIC COW",
        {"Moo. I came up here to *think*. It's a very good place to be a cow in a trunk.",
         "Every box contains a smaller cow. I'm the *smallest* one up here, relatively."},
        "Moo. (Still the smallest one, relatively.)", "met_cow_attic");

    // --- Gate / Afterparty -------------------------------------------------------
    t["boss_prism_warden"] = chain("THE PRISM WARDEN",
        {"THE COLOURS ARE SPENT. GO ON. THE LIGHT IS YOURS."},
        "", "");
    t["npc_host_mandala"] = chain("THE HOST",
        {"THERE you are! Everybody -- *THERE THEY ARE!* I've saved you the whole room.",
         "I'm the part of the dream that threw the party. You walked all this way, so I'll tell you the secret.",
         "The secret is: every room you passed through was *also a guest*. They came to see you come. Look around.",
         "Thank you for visiting. Stay as long as you like. Come back whenever. The party is ~always on~, "
         "somewhere in you. Here -- the tenth colour. It goes with everything."},
        "Welcome back! The music's the same. *You're* what changed.", "met_host", "afterparty_ending", "color_ten");
    t["npc_dj_tessellator"] = chain("DJ TESSELLATOR",
        {"I only play records made of smaller records. This one is a *gift*, folded forty times.",
         "Drop the beat! ...I mean, ~lower it gently~ onto the floor."},
        "This one goes out to every version of you in the audience.", "met_dj");
    t["npc_cow_dancer"] = chain("DANCING COW",
        {"Moo-oo-ooo! I only know one move and it's *the cow*. It works in every dimension.",
         "Do you want to be the cow, or watch me be the cow?"},
        "Moo. (Dancing. Do not disturb the cow.)", "met_cow_dancer");
    t["npc_jelly_bartender"] = ask("THE BARTENDER",
        "What'll it be? We serve everything in the order it was *about to happen*.",
        "Surprise me.", "One glass of the afternoon you forgot. Garnished with a lime-coloured sound.",
        "Just water.", "Water. Ha! The most psychedelic drink there is. It *reflects*.",
        "Same again? Or something you haven't had yet?", "met_bartender");
    t["npc_eye_bouncer"] = chain("THE BOUNCER",
        {"Name? ...You don't have to say it. I can see it on you. *Well* lit.",
         "You're on the list. You've always been on the list. I've been watching."},
        "Move along inside. Everyone's looking at you. Be *fabulous*.", "met_bouncer");
    t["npc_clock_guest"] = chain("A GUEST (CLOCK)",
        {"I came an hour late and I'm still early. That's the *party effect*.",
         "Have you noticed that no one here is old? It's the clocks. They've decided to be ^generous^."},
        "Tick, tock, dance.", "met_clock_guest");
    t["npc_mirror_guest"] = chain("YOU (EVEN LATER)",
        {"Hi. I'm the one that stayed for the afterparty. It's very good. It never ends.",
         "Don't worry. It *does* end. That's what makes you want to dance."},
        "I'm not a reflection. I'm a reservation.", "met_mirror_guest");
    t["npc_spiral_monk_guest"] = chain("SPIRAL MONK",
        {"I used to descend. Tonight I *spiral*. Both are down. Both are up.",
         "Every turn is the same step in a different room. I'm having a lovely time."},
        "Round and round. The music's got the shape of me.", "met_spiral_monk");
    t["npc_lava_sage"] = ask("THE LAVA SAGE",
        "Warm things rise. Loved things sink. The lamp doesn't care which; it just keeps the *mix*.",
        "What's the seed?", "A little lava seed from the base of the lamp. Plant it somewhere that's about to melt. "
                            "It's a very good seed. It remembers being the whole lamp.",
        "What's the couch shaped like?", "Like a decision you'll make later. Sit down on it and you've made it. "
                                          "Sorry. Not sorry.",
        "Still warm? Stay as long as the lamp does.", "met_lava_sage");
    t["npc_clock_lounge"] = chain("LOUNGE CLOCK",
        {"I'm a clock that's *melted* and decided it likes it. I now tell the time in ~puddles~.",
         "It's roughly: late. And also: lovely."},
        "Roughly late. Roughly lovely.", "met_clock_lounge");
}
