#include "hud.h"
#include "cl_util.h"
#include "WeaponCoF.h"
#include <GL/gl.h>
#include <stdio.h> 
#include <stdlib.h> // For atof

// --- TGA Loader (Direct OpenGL) ---
int LoadTGA(const char *szFilename)
{
    int length = 0;
    // Use the Client Engine function to load the file
    unsigned char *buffer = (unsigned char *)gEngfuncs.COM_LoadFile((char *)szFilename, 5, &length);

    if (!buffer)
    {
        gEngfuncs.Con_Printf("Error: Could not load texture %s\n", szFilename);
        return 0;
    }

    int width = buffer[12] + (buffer[13] << 8);
    int height = buffer[14] + (buffer[15] << 8);
    int bpp = buffer[16];

    if (bpp != 24 && bpp != 32) 
    {
        gEngfuncs.Con_Printf("Error: Texture %s has unsupported BPP %d\n", szFilename, bpp);
        // Note: FreeFile might not be exposed in client headers, so we skip free if uncertain
        // or use gEngfuncs.COM_FreeFile(buffer) if declared in cl_util.h
        return 0;
    }

    int mode = (bpp == 32) ? GL_RGBA : GL_RGB;
    unsigned char *data = buffer + 18; // Skip TGA header

    // Swap BGR to RGB (TGA quirks)
    for (int i = 0; i < width * height; i++)
    {
        int index = i * (bpp / 8);
        unsigned char temp = data[index];
        data[index] = data[index + 2];
        data[index + 2] = temp;
    }

    GLuint textureId;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, mode, width, height, 0, mode, GL_UNSIGNED_BYTE, data);

    // gEngfuncs.COM_FreeFile(buffer); // Uncomment if COM_FreeFile is available in cl_util.h
    return (int)textureId;
}

// --- Parser Logic ---
void CBasePlayerWeapon_CoF::LoadWeaponData(const char *pszName) {
    char szPath[256];
    sprintf(szPath, "inventoryitems/weapons/%s.txt", pszName);

    // 1. Load File into Memory
    int length = 0;
    char *pMemFile = (char *)gEngfuncs.COM_LoadFile(szPath, 5, &length);
    
    if (!pMemFile) {
        gEngfuncs.Con_Printf("WeaponParser: Could not open %s\n", szPath);
        return;
    }

    // 2. Parse Tokens
    // We use a manual pointer approach because COM_ParseFile behaves differently on client/server
    char *pToken = pMemFile;
    char token[1024];
    
    while ( 1 ) 
    {
        pToken = gEngfuncs.COM_ParseFile(pToken, token);
        if ( !pToken ) break; // End of file
        if ( !token[0] ) break; 

        if (!stricmp(token, "ironsight_forward")) {
            pToken = gEngfuncs.COM_ParseFile(pToken, token);
            this->m_fIronSightForward = atof(token);
        }
        else if (!stricmp(token, "ironsight_right")) {
            pToken = gEngfuncs.COM_ParseFile(pToken, token);
            this->m_fIronSightRight = atof(token);
        }
        else if (!stricmp(token, "inventory_picture")) {
            pToken = gEngfuncs.COM_ParseFile(pToken, token);
            this->m_iInventoryTextureID = LoadTGA(token); 
        }
    }
    
    // gEngfuncs.COM_FreeFile(pMemFile);
}