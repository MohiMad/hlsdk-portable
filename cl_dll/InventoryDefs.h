#ifndef INVENTORY_DEFS_H
#define INVENTORY_DEFS_H

// Maximum slots in the inventory grid (4x5 grid = 20 slots)
#define MAX_INVENTORY_SLOTS 20

// The structure representing a single item in the UI/Logic
struct InventoryEntry_t {
    int iID;          // internal ID (-1 or 0 = empty)
    int iTextureID;   // OpenGL texture ID for the icon
    int iCount;       // Primary Ammo/Quantity
    int iClip;        // Secondary/Clip count
    int iFlags;       // State flags (equipped, etc)
};

// The global array residing in client.dll
extern InventoryEntry_t g_PlayerInventory[MAX_INVENTORY_SLOTS];

#endif // INVENTORY_DEFS_H
