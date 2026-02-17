#ifndef WEAPON_COF_H
#define WEAPON_COF_H

#include "cl_dll.h" // Standard client definitions

// Define a standalone class for the Client to use.
// We do not inherit from CBasePlayerWeapon here to avoid pulling in Server logic.
class CBasePlayerWeapon_CoF 
{
public:
    // Offset 0x244: Forward offset for Iron Sights
    float m_fIronSightForward;

    // Offset 0x248: Right/Left offset for Iron Sights
    float m_fIronSightRight;

    // Offset 0x24C: Up/Down offset for Iron Sights
    float m_fIronSightUp;

    // Offset 0x250: Field of View Zoom
    float m_fIronSightZoom;

    // Offset 0x254: UI Icon Link
    int m_iInventoryTextureID;

    // Helper to load data
    virtual void LoadWeaponData(const char *pszName);
};

#endif // WEAPON_COF_H