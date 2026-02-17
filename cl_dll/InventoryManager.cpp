#include "hud.h"
#include "cl_util.h"
#include "InventoryDefs.h"

// THIS LINE IS CRITICAL: It allocates the memory
InventoryEntry_t g_PlayerInventory[MAX_INVENTORY_SLOTS];

// Init function (optional but good practice)
void InitInventory( void )
{
    memset( g_PlayerInventory, 0, sizeof(g_PlayerInventory) );
    for (int i=0; i<MAX_INVENTORY_SLOTS; i++) {
        g_PlayerInventory[i].iID = -1; // Mark all slots empty
    }
}