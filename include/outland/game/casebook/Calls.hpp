#pragma once
#include "outland/game/campaign/Campaign.hpp"
#include "outland/game/campaign/Phone.hpp"

namespace outland::game::career::payroll {
// Use the existing call history, so a finished conversation stays finished
// across reloads. A player returning late hears only the latest development.
inline std::optional<campaign::Call> follow_up(const campaign::Phone& phone, const campaign::PhoneContext& c) {
    if ((!c.cop && !c.gang) || c.payroll < 1 || c.payroll > 4) return {};
    const std::string topic = (c.cop ? "pay_badge_" : "pay_crew_") + std::to_string(c.payroll);
    if (phone.said(topic)) return {};
    const auto call = [&](const char* caller, const char* one, const char* two) {
        return campaign::Call{caller, topic, {one, two}, std::nullopt, ""};
    };
    constexpr auto ron = campaign::Story::ron;
    constexpr auto chief = "Ĉefo Marko Forta";
    constexpr auto dario = campaign::Story::brother_name;
    if (c.cop) {
        switch (c.payroll) {
        case 1: return call(chief,
            "I was ten when they shot my father. My mother nearly died too.",
            "He wore the Green Hand on his chest. A mark on a bag proves nothing. Find out who got paid.");
        case 2: return c.names_safe ? call(ron,
            "A driver came by looking for you. Wouldn't give a name. Said you'd understand.",
            "He left a key in Espera. Finish your next regular job. He needs time to get clear.")
            : call(chief,
            "The list went on my desk. By supper the Iron Dogs in Roka had a copy.",
            "The signatures look too neat. Do one regular job while I get the union book.");
        case 3: return c.names_safe ? call(chief,
            "That stamp from Espera fits every envelope. One stamp. Twelve men.",
            "Have a look at the postmark on the back. Someone mailed the money home.")
            : call(ron,
            "They showed me the signatures. Same little ink blot under every one.",
            "If you find the envelopes, turn them over. A postmark tells you where the money went.");
        case 4: return c.names_safe ? call(chief,
            "Twelve families collected their wages. Nobody had to come through my door.",
            "When I was ten, I'd have given anything for one ordinary payday like that.")
            : call(chief,
            "We recovered the pay. I asked the twelve to come in and make statements.",
            "Not one came. I keep thinking about who else got to read that list.");
        }
    }
    switch (c.payroll) {
    case 1: return call(ron,
        "When they pulled you out of the water, I thought the ships were behind you.",
        "Now the drivers say you're asking about their wages. Who wants to know, {name}?");
    case 2: return c.names_safe ? call(ron,
        "The men at the depot say you brought the book back without a single name in it.",
        "One regular job, then follow the lead south. If you're running your own show, ask the boss for work.")
        : call(dario,
        "A payroll is a fine thing. Tells you who needs money, and how badly.",
        "Your boss traded it for a lead in Espera. Do one regular job first. Ask for work if you need to.");
    case 3: return c.names_safe ? call(dario,
        "Twelve sealed envelopes at the depot. Nobody took a cut. That's going to take some explaining.",
        "Get the receipts from Roka. A boss can argue with you. Harder to argue with twelve signatures.")
        : call(ron,
        "I counted the money twice. Three hundred short. The drivers know it, too.",
        "The Iron Dogs started as a union. They still know what a day's work is worth.");
    case 4: return c.names_safe ? call(ron,
        "A driver left twelve loaves on my step this morning. No card. No names.",
        "Come by for supper, {name}. I can't eat all this bread.")
        : call(dario,
        "Three hundred out of your own pocket to keep the peace. The Iron Dogs got their fair pay.",
        "Your boss still has twelve names. Who do you think got the better deal?");
    }
    return {};
}
}
