#include "Interface/Brain.cpp"
#include "deck_library.h"

void parse_message(const std::vector<uint8_t>& buffer,CardDatabase& data);
void draw_card(const std::vector<uint8_t>& message, CardDatabase& data);
void new_phase(const std::vector<uint8_t>& message);
void print_message(const std::vector<uint8_t>& message);
uint32_t read_uint32(const std::vector<uint8_t>& message, size_t offset);

int main() {
    DuelContext context;
    CardDatabase data;
    
    data.Open("BabelCDB/cards.cdb");
    OCG_Duel cur_duel = create_duel(context);
    if(!cur_duel){
        return 1;
    }
    load_deck(YUGI_KAIBA_BEAT, 0, cur_duel);
    load_deck(YUGI_KAIBA_BEAT, 1, cur_duel);
    //diagnostic_test(cur_duel);
    start_duel(cur_duel);
    for(int i = 0; i < 7; i++){
        process_duel(cur_duel);
        std::vector<uint8_t> message = get_message(cur_duel);
        parse_message(message, data);
    }
    destroy_duel(cur_duel, context);

    return 0;
}

void parse_message(
    const std::vector<uint8_t>& buffer,
    CardDatabase& data)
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
                draw_card(message, data);
                break;
            case MSG_NEW_PHASE:
                new_phase(message);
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

void draw_card(
    const std::vector<uint8_t>& message,
    CardDatabase& data)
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
              << " drew " << num_cards << " cards: [";

    for (uint32_t i = 0; i < num_cards; ++i)
    {
        size_t offset = 6 + (i * 8);

        uint32_t card_id = read_uint32(message, offset);

        if (i > 0)
            std::cout << ", ";

        std::cout << data.GetCardName(card_id);
    }

    std::cout << "]\n";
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

uint32_t read_uint32(
    const std::vector<uint8_t>& message,
    size_t offset)
{
    return static_cast<uint32_t>(message[offset])
         | (static_cast<uint32_t>(message[offset + 1]) << 8)
         | (static_cast<uint32_t>(message[offset + 2]) << 16)
         | (static_cast<uint32_t>(message[offset + 3]) << 24);
}