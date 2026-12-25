#include <assert.h>
#include <stdint.h>
#include "../src/bb_base.h"

int main(void)
{
    const uint8_t play[] = {BB_SX_ID0, BB_SX_ID1, BB_SX_ID2, BB_CMD_PLAY, 1};
    const uint8_t foreign[] = {BB_SX_ID0, BB_SX_ID1, 0, BB_CMD_PLAY, 1};
    const uint8_t select[] = {BB_SX_ID0, BB_SX_ID1, BB_SX_ID2, BB_CMD_SELECT, 5, 50, 0};
    const uint8_t beyond[] = {BB_SX_ID0, BB_SX_ID1, BB_SX_ID2, BB_CMD_SELECT + 1};
    uint8_t reply[160];
    bb_master hold = {0};

    assert(bb_sx_command(play, sizeof play) == BB_CMD_PLAY);
    assert(bb_sx_command(select, sizeof select) == BB_CMD_SELECT);
    assert(bb_sx_command(beyond, sizeof beyond) == 0);
    assert(bb_sx_command(foreign, sizeof foreign) == 0);
    assert(bb_sx_ack(reply, BB_CMD_PLAY, 0) == 8);
    assert(reply[4] == BB_CMD_ACK && reply[5] == BB_CMD_PLAY && reply[6] == 0);
    assert(bb_sx_ack(reply, BB_CMD_PLAY, 1) == 8 && reply[6] == 1);
    bb_master_hold(&hold, 0);
    assert(hold.held && bb_master_from_pot(&hold, 0) == 0);
    bb_master_release(&hold);
    assert(!hold.held);
    return 0;
}
