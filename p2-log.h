/**************************************************************************/
/*                                                                        */
/* L'aplicació UEB amb sockets TCP/IP                                     */
/* Fitxer capçalera p2-log.h: funcions per escriure el fitxer de "log"    */
/* del servidor (serUEB.log).                                             */
/*                                                                        */
/* És un fitxer només-capçalera: totes les funcions són "static inline",  */
/* per tant n'hi ha prou amb fer #include "p2-log.h" a p2-serUEB.c (no    */
/* cal tocar el Makefile). Inclou-lo NOMÉS en un fitxer .c.               */
/*                                                                        */
/* Cada línia del log té el format:                                       */
/*   [AAAA-MM-DD hh:mm:ss] [TIPUS] <informació> --> <TextRes>             */
/* on <TextRes> és el text que retornen les funcions de la capa UEB/TCP.  */
/*                                                                        */
/* Ús típic:                                                              */
/*   LOG_Obre("serUEB.log");                                              */
/*   LOG_IniciServidor(port, TextRes);                                    */
/*   LOG_Connexio(IPrem, portrem, IPloc, portloc, TextRes);               */
/*   LOG_Peticio(Tipus, NomFitx, IPrem, portrem, IPloc, portloc,          */
/*               ret, TextRes);                                           */
/*   LOG_Error("UEBs_AcceptaConnexio()", TextRes);                        */
/*   LOG_Tanca();                                                         */
/*                                                                        */
/**************************************************************************/

#ifndef P2_LOG_H
#define P2_LOG_H

#include <stdio.h>
#include <time.h>
#include <string.h>   /* strcmp, per distingir OBT de PUJ (MC2) */

#define LOG_NOM_FITXER "serUEB.log"

/* Fitxer de log obert (NULL si no s'ha obert o ha fallat l'obertura).    */
static FILE *LOG_fp = NULL;

/* Funció interna: escriu una línia "[data] [Tipus] Info --> TextRes".    */
/* Si Info és NULL o buit, només s'escriu el TextRes.                     */
static inline void LOG_EscriuLinia(const char *Tipus, const char *Info, const char *TextRes)
{
    time_t ara;
    struct tm *tm;
    char hora[32] = "data desconeguda";

    if (LOG_fp == NULL) return;

    ara = time(NULL);
    tm = localtime(&ara);
    if (tm != NULL) strftime(hora, sizeof(hora), "%Y-%m-%d %H:%M:%S", tm);

    if (TextRes == NULL) TextRes = "";

    if (Info != NULL && Info[0] != '\0')
        fprintf(LOG_fp, "[%s] [%s] %s --> %s\n", hora, Tipus, Info, TextRes);
    else
        fprintf(LOG_fp, "[%s] [%s] %s\n", hora, Tipus, TextRes);

    fflush(LOG_fp);   /* que quedi escrit encara que el S acabi malament   */
}

/* Obre (en mode afegir) el fitxer de log "NomFitx". Si NomFitx és NULL,  */
/* s'obre LOG_NOM_FITXER ("serUEB.log").                                  */
/* Retorna:                                                               */
/*  0 si tot va bé;                                                       */
/* -1 si no s'ha pogut obrir (les altres funcions no faran res).          */
static inline int LOG_Obre(const char *NomFitx)
{
    if (NomFitx == NULL) NomFitx = LOG_NOM_FITXER;
    if (LOG_fp != NULL) return 0;          /* ja estava obert              */
    LOG_fp = fopen(NomFitx, "a");
    return (LOG_fp == NULL) ? -1 : 0;
}

/* Tanca el fitxer de log (si estava obert).                              */
static inline void LOG_Tanca(void)
{
    if (LOG_fp != NULL) {
        LOG_EscriuLinia("INFO", NULL, "Fitxer de log tancat");
        fclose(LOG_fp);
        LOG_fp = NULL;
    }
}

/* Línia informativa genèrica amb el TextRes.                             */
static inline void LOG_Info(const char *TextRes)
{
    LOG_EscriuLinia("INFO", NULL, TextRes);
}

/* Error/mal funcionament: "Funcio" és qui ha fallat (p.e.                */
/* "UEBs_AcceptaConnexio()") i TextRes el text d'error que ha retornat.   */
static inline void LOG_Error(const char *Funcio, const char *TextRes)
{
    LOG_EscriuLinia("ERROR", Funcio, TextRes);
}

/* El S s'ha iniciat (o no) al #port TCP "portTCP".                       */
/* "ret" és el valor retornat per UEBs_IniciaServ() (0 bé, -1 error).     */
static inline void LOG_IniciServidor(int portTCP, int ret, const char *TextRes)
{
    char info[64];
    snprintf(info, sizeof(info), "Inici del S al #port TCP %d", portTCP);
    LOG_EscriuLinia(ret < 0 ? "ERROR" : "INICI", info, TextRes);
}

/* Un C s'ha connectat: @socket de C (IPrem:portrem) i S (IPloc:portloc). */
static inline void LOG_Connexio(const char *IPrem, int portrem,
                                const char *IPloc, int portloc,
                                const char *TextRes)
{
    char info[128];
    snprintf(info, sizeof(info), "Connexio C=%s:%d S=%s:%d",
             IPrem, portrem, IPloc, portloc);
    LOG_EscriuLinia("CONNEXIO", info, TextRes);
}

/* Es tanca la connexió amb un C (l'ha tancada el C o el S).              */
static inline void LOG_Desconnexio(const char *IPrem, int portrem,
                                   const char *IPloc, int portloc,
                                   const char *TextRes)
{
    char info[128];
    snprintf(info, sizeof(info), "Desconnexio C=%s:%d S=%s:%d",
             IPrem, portrem, IPloc, portloc);
    LOG_EscriuLinia("DESCONNEXIO", info, TextRes);
}

/* Una petició UEB: tipus ("OBT" o "PUJ"), nom_fitxer, @sockets de C i S, */
/* i el resultat segons el tipus i "ret" (el valor retornat per           */
/* UEBs_ServeixPeticio()):                                                */
/*          OBT                       PUJ (MC2)                           */
/*   0  -> SERVIT (fitxer enviat)     CREAT (fitxer creat al S)           */
/*   1  -> NO EXISTEIX                NO CREAT (ja existeix o no es pot   */
/*                                    crear; el detall és a TextRes)      */
/*   altres -> ERROR (sockets, protocol, ...)                             */
static inline void LOG_Peticio(const char *TipusPeticio, const char *NomFitx,
                               const char *IPrem, int portrem,
                               const char *IPloc, int portloc,
                               int ret, const char *TextRes)
{
    char info[256];
    const char *resultat;

    int es_puj = (strcmp(TipusPeticio, "PUJ") == 0);

    if (ret == 0)      resultat = es_puj ? "CREAT"    : "SERVIT";
    else if (ret == 1) resultat = es_puj ? "NO CREAT" : "NO EXISTEIX";
    else               resultat = "ERROR";

    snprintf(info, sizeof(info), "%s %.100s, C=%s:%d S=%s:%d (%s)",
             TipusPeticio, NomFitx, IPrem, portrem, IPloc, portloc, resultat);
    LOG_EscriuLinia(ret == 0 || ret == 1 ? "PETICIO" : "ERROR", info, TextRes);
}

#endif /* P2_LOG_H */
