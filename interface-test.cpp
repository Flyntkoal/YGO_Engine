#include "Interface/Brain.cpp"
#include "deck_library.h"

void parse_message(const std::vector<uint8_t>& buffer);
void draw_card(const std::vector<uint8_t>& message);
void new_phase(const std::vector<uint8_t>& message);
void select_chain(const std::vector<uint8_t>& message);
void select_idle_command(const std::vector<uint8_t>& message);
void print_message(const std::vector<uint8_t>& message);
uint32_t read_uint32(const std::vector<uint8_t>& message, size_t offset);
void print_card_list(const std::vector<uint8_t>& message, size_t init_offset, size_t per_card_offset);

OCG_Duel cur_duel;
CardDatabase data;

int main() {
    DuelContext context;
    
    data.Open("BabelCDB/cards.cdb");
    cur_duel = create_duel(context);
    if(!cur_duel){
        return 1;
    }
    load_deck(PLUNDER_PATROL, 0, cur_duel);
    load_deck(YUGI_KAIBA_BEAT, 1, cur_duel);
    //diagnostic_test(cur_duel);
    start_duel(cur_duel);
    for(int i = 0; i < 10; i++){
        process_duel(cur_duel);
        std::vector<uint8_t> message = get_message(cur_duel);
        parse_message(message);
    }
    destroy_duel(cur_duel, context);

    return 0;
}

void parse_message(
    const std::vector<uint8_t>& buffer)
{
    size_t offset = 0;

    while (offset + 4 <= buffer.size())
    {
        // Read message length.
        uint32_t message_length =
            read_uint32(buffer, offset);

        offset += 4;

        // Validate message length.
        if (message_length == 0 ||
            message_length > buffer.size() - offset)
        {
            std::cerr << "Invalid message length!\n";
            return;
        }

        // Extract the actual message.
        std::vector<uint8_t> message(
            buffer.begin() + offset,
            buffer.begin() + offset + message_length
        );

        switch (message[0])
        {
            case MSG_NEW_TURN:
                std::cout << "Start turn player " << int(message[1]) + 1 << std::endl;
                break;
            case MSG_DRAW:
                draw_card(message);
                break;
            case MSG_NEW_PHASE:
                new_phase(message);
                break;
            case MSG_SELECT_CHAIN:
                select_chain(message);
                break;
            case MSG_HINT:
                break;
            case MSG_SELECT_IDLECMD:
                select_idle_command(message);
                break;

            default:
                print_message(message);
                break;
        }

        offset += message_length;
    }
}

void new_phase(const std::vector<uint8_t>& message)
{
    int player = message[2];
    std::cout << "New Phase: ";
    switch(message[1]){
        case PHASE_DRAW:
            std::cout << "Draw ";
            break;
        case PHASE_STANDBY:
            std::cout << "Standby ";
            break;
        case PHASE_MAIN1:
            std::cout << "Main 1 ";
            break;
        case PHASE_BATTLE:
            std::cout << "Battle ";
            break;
        case PHASE_MAIN2:
            std::cout << "Main 2 ";
            break;
        case PHASE_END:
            std::cout << "End ";
            break;
    }
    std::cout << "For Player " << player + 1 << std::endl;
}

void draw_card(const std::vector<uint8_t>& message)
{
    if (message.size() < 6)
        return;

    int player = message[1];

    uint32_t num_cards = read_uint32(message, 2);

    if (num_cards > (message.size() - 6) / 8)
    {
        std::cerr << "Invalid draw message!\n";
        return;
    }

    std::cout << "Player " << player + 1
              << " drew " << num_cards << " cards: ";

    print_card_list(message, 2, 4);
}

void select_chain(const std::vector<uint8_t>& message){
    if(message[2] == 0 && message[3] == 0){
        int32_t response = -1;

        OCG_DuelSetResponse(
            cur_duel,
            &response,
            sizeof(response)
        );
    }
    else{
        std::cout << "need decision on chain" << std::endl;
        print_message(message);
    }
}

void select_idle_command(const std::vector<uint8_t>& message)
{
    uint32_t norm_monsters_offset = 2;
    uint32_t norm_summonable_monsters = message[norm_monsters_offset];
    uint32_t sp_monsters_offset = norm_monsters_offset + 4 + (norm_summonable_monsters * 10);
    uint32_t sp_summonable_monsters = message[sp_monsters_offset];
    uint32_t mon_position_change_offset = sp_monsters_offset + 4 + (sp_summonable_monsters * 10);
    uint32_t mon_with_changeable_positions = message[mon_position_change_offset];
    uint32_t set_monsters_offset = mon_position_change_offset + 4 + (mon_with_changeable_positions * 7);
    uint32_t setable_monsters = message[set_monsters_offset];
    uint32_t sp_tr_set_offset = set_monsters_offset + 4 + (setable_monsters * 10);
    uint32_t sp_tr_can_set = message[sp_tr_set_offset];
    uint32_t effects_offset = sp_tr_set_offset + 4 + (sp_tr_can_set * 10);
    uint32_t effects_can_activate = message[effects_offset];
    uint32_t battle_phase_offset = effects_offset + 4 + (effects_can_activate * 19);
    uint32_t end_phase_offset = battle_phase_offset + 1;

    std::cout << "Select Next Action Player " << message[1] + 1 << ":" << std::endl;
    if(norm_summonable_monsters){
        std::cout << "Monsters that can be Normal Summoned (" << norm_summonable_monsters << "): ";
        print_card_list(message, norm_monsters_offset, 6);
    }
    if(sp_summonable_monsters){
        std::cout << "Monsters that can be Special Summoned (" << sp_summonable_monsters << "): ";
        print_card_list(message, sp_monsters_offset, 6);
    }
    if(mon_with_changeable_positions){
        std::cout << "Monsters that can change Battle Position (" << mon_with_changeable_positions << "): ";
        print_card_list(message, mon_position_change_offset, 3);
    }
    if(setable_monsters){
        std::cout << "Monsters that can be set (" << setable_monsters << "): ";
        print_card_list(message, set_monsters_offset, 6);
    }
    if(sp_tr_can_set){
        std::cout << "Spells/Traps that can be set (" << sp_tr_can_set << "): ";
        print_card_list(message, sp_tr_set_offset, 6);
    }
    if(effects_can_activate){
        std::cout << "Cards/Effects that Can Be Activated (" << effects_can_activate << "): ";
        print_card_list(message, effects_offset, 15);
    }
    if(message[battle_phase_offset]){
        std::cout << "Player can go to Battle Phase" << std::endl;
    }
    if(message[end_phase_offset]){
        std::cout << "Player can go to End Phase" << std::endl;
    }
}

void print_message(const std::vector<uint8_t>& message)
{
    std::cout << "Unknown message (" << message.size() << " bytes): ";

    for (uint8_t byte : message)
    {
        std::cout << std::hex
                  << std::setw(2)
                  << std::setfill('0')
                  << static_cast<int>(byte)
                  << " ";
    }

    std::cout << std::dec << std::endl;
}

uint32_t read_uint32(const std::vector<uint8_t>& message, size_t offset)
{
    return static_cast<uint32_t>(message[offset])
         | (static_cast<uint32_t>(message[offset + 1]) << 8)
         | (static_cast<uint32_t>(message[offset + 2]) << 16)
         | (static_cast<uint32_t>(message[offset + 3]) << 24);
}

void print_card_list(const std::vector<uint8_t>& message, size_t init_offset, size_t per_card_offset){
    uint32_t num_cards = read_uint32(message, init_offset);
    uint32_t card_offset = 4 + per_card_offset;

    if (num_cards > (message.size() - (init_offset + 4)) / card_offset)
    {
        std::cerr << "Invalid card list!\n";
        return;
    }

    std::cout << "[";

    for (uint32_t i = 0; i < num_cards; ++i)
    {
        size_t cur_offset = init_offset + 4 + (i * card_offset);

        uint32_t card_id = read_uint32(message, cur_offset);

        if (i > 0)
            std::cout << ", ";

        std::cout << data.GetCardName(card_id);
    }

    std::cout << "]" << std::endl;
}