#include "game.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <map>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>

using namespace std;
using Clock = chrono::steady_clock;

namespace {
struct Player {
    string name, code;
    int room = 4, health = 24, coins = 2, tonics = 1, scrap = 0, quest = 0;
    bool blade = false, key = false;
    int power() const { return blade ? 7 : 4; }
};
struct Beast {
    string name;
    int maximum, damage;
    int health = maximum, turn = 0;
    Clock::time_point returns{};
    bool ready() {
        if (!health && Clock::now() >= returns) {
            health = maximum;
            turn = 0;
        }
        return health > 0;
    }
    string status() const {
        return name + "  " + to_string(health) + "/" + to_string(maximum) +
            " HP  |  " + (turn % 3 == 2 ? "Winding up! GUARD now." : "ATTACK to strike.");
    }
};
map<int,Player> players;
map<int,Beast> beasts = {
    {6, {"Drowned Sexton", 20, 3}},
    {7, {"Tin Crab", 10, 2}},
    {9, {"Velvet Moth", 42, 5}}
};
const array<string,6> dirs{"north","east","south","west","up","down"};
const array<string,10> labels{"Bells","Stair","Hall","Forge","Quay","Market","Mercy","Flats","Whale","Lamp"};

string lower(string text) {
    for (char& c : text) c = tolower(static_cast<unsigned char>(c));
    return text;
}

void announce(int room, const string& line, int except = -1) {
    for (auto& [id,p] : players)
        if (!p.name.empty() && id != except && (room < 0 || room == p.room))
            sendText(id,line);
}

string inventory(const Player& p) {
    string s = to_string(p.health) + "/24 HP  |  " + (p.blade ? "Tin sabre" : "Boat hook") +
        " (+" + to_string(p.power()) + ")  |  " + to_string(p.coins) + " coins  |  " +
        to_string(p.tonics) + " tonic  |  " + to_string(p.scrap) + " scrap";
    if (p.key) s += "  |  Verdigris key";
    return s;
}

void update(int id, const Player& p) {
    state(id, p.name + " " + to_string(p.room) + " " + to_string(p.health) + " " +
        to_string(p.coins) + " " + to_string(p.tonics) + " " + to_string(p.scrap) +
        " " + to_string(p.quest) + " " + to_string(p.power()) + " " + script("objective",p.quest));
}

string routes(int room) {
    return script("routes",room) + (room == 1 ? "9-" : room == 9 ? "-1" : "--");
}

void look(int id, Player& p) {
    int r = p.room;
    string exits = routes(r);
    string line = "~ " + script("title",r) + " ~\n" + script("describe",r);
    if (beasts.contains(r)) {
        auto& b = beasts.at(r);
        line += "\n" + (b.ready() ? b.status() : b.name + " lies still. The tide will bring it back.");
    }
    for (auto& [other,q] : players)
        if (other != id && !q.name.empty() && q.room == r) line += "\nHere: " + q.name;
    line += "\nExits:";
    for (size_t i=0; i<dirs.size(); ++i)
        if (exits.at(i) != '-') line += "  " + dirs[i];
    sendText(id,line);
}

void moveTo(int id, Player& p, int dest, string verb) {
    announce(p.room,p.name + " " + verb + ".",id);
    p.room = dest;
    announce(dest,p.name + " arrives in a swirl of salt.",id);
    look(id,p);
}

void fight(int id, Player& p, bool guard) {
    if (!beasts.contains(p.room)) return sendText(id,"Only shadows here.");
    auto& b = beasts.at(p.room);
    if (!b.ready()) return sendText(id,"The tide is drawing it back. Try again shortly.");
    bool heavy = b.turn % 3 == 2;
    int hit = guard ? (heavy ? 8 : 0) : p.power();
    b.health = max(0,b.health-hit);
    announce(p.room,p.name + (guard ? (heavy ? " parries and counters" : " braces") : " strikes") +
        " for " + to_string(hit) + ".");
    if (!b.health) {
        b.returns = Clock::now() + 20s;
        announce(p.room,b.name + " falls! Everyone here gains 3 coins and a scrap of tin.");
        for (auto& [other,q] : players) {
            if (q.name.empty() || q.room != p.room) continue;
            q.coins += 3;
            ++q.scrap;
            if (q.room == 6) {
                q.quest |= 2;
                sendText(other,"You claim the ember spark.");
            }
            if (q.room == 9) {
                q.quest |= 8;
                sendText(other,"The lens is free! LIGHT the beacon.");
            }
            if (other != id) update(other,q);
        }
        return;
    }
    ++b.turn;
    int hurt = guard ? 0 : b.damage * (heavy ? 3 : 1);
    p.health -= hurt;
    if (hurt) announce(p.room,b.name + " hits " + p.name + " for " + to_string(hurt) + ".");
    if (p.health <= 0) {
        p.health = 24;
        p.coins = max(0,p.coins-1);
        sendText(id,"The tide takes you. Iona hauls you ashore, one coin lighter.");
        return moveTo(id,p,4,"vanishes under the waves");
    }
    announce(p.room,b.status());
    sendText(id,to_string(p.health) + "/24 HP");
}

// Local checkpoints are opt-in. Only generated hex codes are used as filenames.
bool validName(const string& name) {
    return name.size() >= 2 && name.size() <= 16 &&
        all_of(name.begin(),name.end(),[](unsigned char c){return isalpha(c);});
}

void save(int id, Player& p) {
    try {
        filesystem::create_directories("saves");
        if (p.code.empty()) {
            random_device entropy;
            for (int i=0; i<24; ++i) p.code += "0123456789abcdef"[entropy() % 16];
        }
        auto path = "saves/" + p.code;
        ofstream out;
        out.exceptions(ios::failbit | ios::badbit);
        out.open(path + ".tmp");
        out << p.name << ' ' << p.room << ' ' << p.health << ' ' << p.coins << ' '
            << p.tonics << ' ' << p.scrap << ' ' << p.quest << ' ' << p.blade << ' ' << p.key << '\n';
        out.close();
        filesystem::rename(path + ".tmp",path);
        sendText(id,"Saved. Keep this private. At the name prompt enter: resume " + p.code);
    } catch (const exception&) {
        sendText(id,"Could not write the checkpoint. Your current session is still active.");
    }
}

bool restore(Player& p, const string& code) {
    if (code.size()!=24 || code.find_first_not_of("0123456789abcdef")!=string::npos) return false;
    ifstream file("saves/" + code);
    if (!(file >> p.name >> p.room >> p.health >> p.coins >> p.tonics >> p.scrap
               >> p.quest >> p.blade >> p.key)) return false;
    p.code = code;
    return validName(p.name) && p.room>=0 && p.room<=9 && p.health>0 && p.health<=24
        && p.quest>=0 && p.quest<=31 && p.coins>=0 && p.tonics>=0 && p.scrap>=0;
}

void play(int id, Player& p, const string& line) {
    istringstream input(line);
    string v, arg;
    input >> v;
    v = lower(v);
    if (v == "go") { v.clear(); input >> v; v = lower(v); }
    getline(input >> ws,arg);
    int r = p.room;
    auto say = [id](string s){sendText(id,s);};
    if (v.empty() || v == "look" || v == "l") return look(id,p);
    if (v == "save") return save(id,p);
    if (v == "help" || v == "?") return say(
        "Travel   n e s w u d / go north / map / look\n"
        "Explore  talk / search / ring / open / light / quest\n"
        "Survive  attack (a) / guard (g) / drink / rest / buy / forge / inventory (i)\n"
        "Social   who / say words / shout words / tell name words / give name tonic / save / quit\n"
        "Enemies only retaliate when you act in combat. Walk away freely. Allies share spoils.");
    for (size_t i=0; i<dirs.size(); ++i) {
        if (v != dirs[i] && v != dirs[i].substr(0,1)) continue;
        char dest = routes(r).at(i);
        if (dest == '-') return say("No passage that way.");
        if (dest == '9' && (p.quest & 7) != 7) return say("The door needs all three sparks. Check QUEST.");
        return moveTo(id,p,dest-'0',"heads " + dirs[i]);
    }
    if (v == "map") {
        string chart = "                 Lamp\n                  |\n";
        for (int i=0; i<9; ++i) {
            string cell = (r == i ? ">" : " ") + labels[i] + (r == i ? "<" : " ");
            chart += cell + string(9-cell.size(),' ');
            chart += i%3 == 2 ? (i==8 ? "\n" : "\n   |              |              |\n") : "-----";
        }
        return say(chart + "You are at " + script("title",r) + ". North is up the chart.");
    }
    if (v == "quest" || v == "q") {
        string status = "Sparks:";
        for (int i=0;i<3;++i) status += string(p.quest & (1<<i) ? " [x] " : " [ ] ") +
            array<string,3>{"Bell","Ember","Blue"}[i];
        return say(status + "\n" + script("objective",p.quest));
    }
    if (v == "i" || v == "stats" || v == "inventory") return say(inventory(p));
    if (v == "who") {
        for (auto& [other,q] : players)
            if (!q.name.empty()) say(q.name + (q.quest & 16 ? " the Keeper" : "") + " at " + script("title",q.room));
        return;
    }
    if (v == "say" || v == "shout") {
        if (arg.empty()) return say("What do you want to say?");
        return announce(v == "say" ? r : -1,p.name + (v=="say" ? " says: " : " shouts: ") + arg);
    }
    if (v == "tell" || v == "give") {
        istringstream words(arg);
        string name, message;
        words >> name;
        getline(words >> ws,message);
        for (auto& [other,q] : players) {
            if (q.name.empty() || lower(q.name)!=lower(name) || other == id) continue;
            if (v == "tell" && !message.empty()) {
                sendText(other,p.name + " whispers: " + message);
                return say("To " + q.name + ": " + message);
            }
            if (v == "give" && lower(message) == "tonic" && p.tonics && q.room == r) {
                --p.tonics;
                ++q.tonics;
                update(other,q);
                return announce(r,p.name + " gives " + q.name + " a tonic.");
            }
            return say("Use TELL name words or GIVE name tonic with a tonic and a nearby friend.");
        }
        return say("No such companion. Check WHO.");
    }
    if (v == "talk") {
        if (r == 4 && (p.quest & 16)) return say("Iona embraces her son. 'Keeper " + p.name + ", we'll name our next ship after you.'");
        return say(script("talk",r));
    }
    if (v == "search" || v == "examine") {
        if (r == 7) {
            if (p.key) return say("Just wet sand now.");
            p.key = true;
            ++p.scrap;
        }
        return say(script("search",r));
    }
    if (v == "attack" || v == "a" || v == "kill") return fight(id,p,false);
    if (v == "guard" || v == "g") return fight(id,p,true);
    if (v == "rest") {
        if (r != 4) return say("Rest at Saltwake Quay.");
        p.health = 24;
        return say("The brazier warms your hands. 24/24 HP.");
    }
    if (v == "buy") {
        if (r != 5 || p.coins < 2) return say("A tonic costs two coins at Eelgrass Market.");
        p.coins -= 2;
        ++p.tonics;
        return say("You buy a steaming tonic.");
    }
    if (v == "drink") {
        if (!p.tonics || p.health == 24) return say("You need a tonic and a wound.");
        --p.tonics;
        p.health = min(24,p.health+12);
        return say("You drink the broth. " + to_string(p.health) + "/24 HP.");
    }
    if (v == "forge") {
        if (p.blade) return say("Your sabre is already keen.");
        if (r != 3 || p.scrap < 2) return say("Bring two scrap to the Tinsmith.");
        p.scrap -= 2;
        p.blade = true;
        return announce(r,"Fen forges a tin sabre for " + p.name + ". Attack power rises to 7.");
    }
    if (v == "ring" && r == 0) {
        if (lower(arg) != script("melody",r)) return say("A sour chord. Find the song in the Hall and RING three notes.");
        p.quest |= 1;
        return announce(r,p.name + " rings the trees awake and catches the bell spark.");
    }
    if (v == "open" && r == 8) {
        if (!p.key) return say("Locked. Try searching the flats.");
        p.quest |= 4;
        return say("The jar clicks open. The blue spark slides under your skin.");
    }
    if (v == "light" && r == 9) {
        if (!(p.quest & 8)) return say("The moth smothers your flame.");
        if (p.quest & 16) return say("Your beacon shines on.");
        p.quest |= 16;
        return announce(-1,"*** FIRST LIGHT ***\n" + p.name +
            " ignites the beacon! A blade of gold cuts the fog. The ship turns, clearing the reef by a yard.\n"
            "Every bell in Saltwake rings for the new Keeper.");
    }
    say("The tide swallows that idea. Try HELP or LOOK.");
}
} // namespace

void join(int id) {
    players[id] = Player{};
    sendText(id,"~ SALTWAKE  /  The Last Beacon ~\nThe fog has teeth tonight. What is your name? (2-16 letters or RESUME code)");
}

void leave(int id) {
    auto it = players.find(id);
    if (it == players.end()) return;
    if (!it->second.name.empty()) announce(it->second.room,it->second.name + " slips into the fog.",id);
    players.erase(it);
}

void command(int id, string line) {
    auto& p = players.at(id);
    if (p.name.empty()) {
        Player candidate;
        if (lower(line).starts_with("resume ")) {
            if (!restore(candidate,line.substr(7))) return sendText(id,"Unknown checkpoint. Try again.");
        } else {
            if (!validName(line)) return sendText(id,"Choose a name of 2-16 letters.");
            candidate.name = line;
        }
        for (auto& [other,q] : players)
            if (lower(q.name)==lower(candidate.name)) return sendText(id,"That name is taken. Choose another.");
        p = candidate;
        announce(p.room,p.name + " emerges from the mist.",id);
        sendText(id,"Welcome, " + p.name + ". Type HELP for commands, MAP for bearings, QUEST for clues. SAVE before leaving.");
        look(id,p);
    } else play(id,p,line);
    update(id,p);
}
