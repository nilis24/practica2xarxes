/**************************************************************************/
/*                                                                        */
/* L'aplicació ECO amb sockets TCP/IP                                     */
/* Fitxer tTCP.c que "implementa" la capa de transport TCP, o més         */
/* ben dit, que encapsula les funcions de la interfície de sockets        */
/* TCP, en unes altres funcions més simples i entenedores: la "nova"      */
/* interfície de sockets TCP.                                             */
/*                                                                        */
/* Autors:                                                                */
/* Data:                                                                  */
/*                                                                        */
/**************************************************************************/

/* Inclusió de llibreries, p.e. #include <sys/types.h> o #include "meu.h" */
/*  (si les funcions externes es cridessin entre elles, faria falta fer   */
/*   un #include del propi fitxer capçalera)                              */

#include <string.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <sys/select.h>
#include <unistd.h>
#include <errno.h>

/* Definició de constants, p.e.,     */

#define LONGITUD_CUA 200

/* Declaració de funcions INTERNES que es fan servir en aquest fitxer     */
/* (les  definicions d'aquestes funcions es troben més avall) per així    */
/* fer-les conegudes des d'aquí fins al final d'aquest fitxer, p.e.,      */

/* int FuncioInterna(arg1, arg2...);                                      */

/* Definició de funcions EXTERNES, és a dir, d'aquelles que es cridaran   */
/* des d'altres fitxers, p.e., int TCP_FuncioExterna(arg1, arg2...) { }   */
/* En termes de capes de l'aplicació, aquest conjunt de funcions externes */
/* són la "nova" interfície de la capa de transport TCP (la "nova"        */
/* interfície de sockets TCP).                                            */

/* Crea un socket TCP “client” a l’@IP “IPloc” i #port TCP “portTCPloc”   */
/* (si “IPloc” és “0.0.0.0” i/o “portTCPloc” és 0 es fa/farà una          */
/* assignació implícita de l’@IP i/o del #port TCP, respectivament).      */
/*                                                                        */
/* "IPloc" és un "string" de C (vector de chars imprimibles acabat en     */
/* '\0') d'una longitud màxima de 16 chars (incloent '\0').               */
/*                                                                        */
/* Retorna:                                                               */
/*  l'identificador del socket creat si tot va bé;                        */
/* -1 si hi ha error.                                                     */
int TCP_CreaSockClient(const char *IPloc, int portTCPloc)
{
    int scon; //file descriptor
    struct sockaddr_in adrloc; //estructura per a guardar la @IP i el port
    int errno_guardat;

    if ((scon = socket(AF_INET, SOCK_STREAM, 0)) == -1) { //es fa que el sistema operatiu creï el socket
        return -1; //si no s'ha creat el socket, es retorna -1
    }

    adrloc.sin_family = AF_INET;
    adrloc.sin_port = htons(portTCPloc);
    adrloc.sin_addr.s_addr = inet_addr(IPloc);
    memset(adrloc.sin_zero, 0, sizeof(adrloc.sin_zero));

    if (bind(scon, (struct sockaddr *)&adrloc, sizeof(adrloc)) == -1) {
        errno_guardat = errno;
        close(scon);
        errno = errno_guardat;
        return -1;
    }

    return scon; //numero del socket
}

/* Crea un socket TCP “servidor” (o en estat d’escolta – listen –) a      */
/* l’@IP “IPloc” i #port TCP “portTCPloc” (si “IPloc” és “0.0.0.0” i/o    */
/* “portTCPloc” és 0 es fa una assignació implícita de l’@IP i/o del      */
/* #port TCP, respectivament).                                            */
/*                                                                        */
/* "IPloc" és un "string" de C (vector de chars imprimibles acabat en     */
/* '\0') d'una longitud màxima de 16 chars (incloent '\0').               */
/*                                                                        */
/* Retorna:                                                               */
/*  l'identificador del socket creat si tot va bé;                        */
/* -1 si hi ha error.                                                     */
int TCP_CreaSockServidor(const char *IPloc, int portTCPloc) //Nil
{
    int sck;
    struct sockaddr_in adrloc;
    int errno_guardat;

    sck = socket(AF_INET, SOCK_STREAM, 0);
    if (sck == -1) {
        return -1;
    }

    adrloc.sin_family = AF_INET;
    adrloc.sin_port = htons(portTCPloc);
    adrloc.sin_addr.s_addr = inet_addr(IPloc);
    memset(adrloc.sin_zero, 0, sizeof(adrloc.sin_zero));

    if (bind(sck, (struct sockaddr *)&adrloc, sizeof(adrloc)) == -1) {
        errno_guardat = errno;
        close(sck);
        errno = errno_guardat;
        return -1;
    }

    if (listen(sck, LONGITUD_CUA) == -1) {
        errno_guardat = errno;
        close(sck);
        errno = errno_guardat;
        return -1;
    }

    return sck;
}

/* El socket TCP “client” d’identificador “Sck” es connecta al socket     */
/* TCP “servidor” d’@IP “IPrem” i #port TCP “portTCPrem” (si tot va bé    */
/* es diu que el socket “Sck” passa a l’estat “connectat” o establert     */
/* – established –). Recordeu que això vol dir que s’estableix una        */
/* connexió TCP (les dues entitats TCP s’intercanvien missatges           */
/* d’establiment de la connexió).                                         */
/*                                                                        */
/* "IPrem" és un "string" de C (vector de chars imprimibles acabat en     */
/* '\0') d'una longitud màxima de 16 chars (incloent '\0').               */
/*                                                                        */
/* Retorna:                                                               */
/*  0 si tot va bé;                                                       */
/* -1 si hi ha error.                                                     */
int TCP_DemanaConnexio(int Sck, const char *IPrem, int portTCPrem)
{
    //Sck->descriptor de socket
    //Iprem->direcció servidor IP remot
    //portTCPrem->Port TCP remot

    struct sockaddr_in adrrem; //estructura per a guardar la direcció del servidor

    adrrem.sin_family = AF_INET; //AF_INET->IPv4
    adrrem.sin_port = htons(portTCPrem); //es guarda el port del servidor
    adrrem.sin_addr.s_addr = inet_addr(IPrem); //es guarda IP del servidor
    for (int i = 0; i < 8; i++) {
        adrrem.sin_zero[i] = '\0';
    }

    //memset(adrrem.sin_zero, 0, sizeof(adrrem.sin_zero));//es posa el camp sin_zero a 0

    if (connect(Sck, (struct sockaddr *)&adrrem, sizeof(adrrem)) == -1) { //es realitza la connexió

        return -1;

        //return -1;//si no es pot establir la connexió es retorna -1
    }

    return 0;
}

/* El socket TCP “servidor” d’identificador “Sck” accepta fer una         */
/* connexió amb un socket TCP “client” remot, i crea un “nou” socket,     */
/* que és el que es farà servir per enviar i rebre dades a través de la   */
/* connexió (es diu que aquest nou socket es troba en l’estat “connectat” */
/* o establert – established –; el nou socket té la mateixa adreça que    */
/* “Sck”).                                                                */
/*                                                                        */
/* Omple “IPrem” i “portTCPrem” amb respectivament, l’@IP i el #port      */
/* TCP del socket remot amb qui s’ha establert la connexió.               */
/*                                                                        */
/* "IPrem" és un "string" de C (vector de chars imprimibles acabat en     */
/* '\0') d'una longitud màxima de 16 chars (incloent '\0').               */
/*                                                                        */
/* Retorna:                                                               */
/*  l'identificador del socket connectat creat si tot va bé;              */
/* -1 si hi ha error.                                                     */
int TCP_AcceptaConnexio(int Sck, char *IPrem, int *portTCPrem) //Nil
{
    int scon;
    struct sockaddr_in adrrem;
    socklen_t long_adrrem;

    long_adrrem = sizeof(adrrem);

    scon = accept(Sck, (struct sockaddr *)&adrrem, &long_adrrem);
    if (scon == -1) {
        return -1;
    }

    strcpy(IPrem, inet_ntoa(adrrem.sin_addr));
    *portTCPrem = ntohs(adrrem.sin_port);

    return scon;
}

/* Envia a través del socket TCP “connectat” d’identificador “Sck” la     */
/* seqüència de bytes escrita a “SeqBytes” (de longitud “LongSeqBytes”    */
/* bytes) cap al socket TCP remot amb qui està connectat.                 */
/*                                                                        */
/* "SeqBytes" és un vector de chars qualsevol (recordeu que en C, un      */
/* char és un enter de 8 bits) d'una longitud >= LongSeqBytes bytes.      */
/*                                                                        */
/* Retorna:                                                               */
/*  el nombre de bytes enviats si tot va bé;                              */
/* -1 si hi ha error.                                                     */
int TCP_Envia(int Sck, const char *SeqBytes, int LongSeqBytes)
{
    //Sck->on escriure
    //SeqBytes->qué escriure
    //LongSeqBytes->quant escriure

    int bytes_escrits = (int)write(Sck, SeqBytes, LongSeqBytes); //es realitza l'enviament
    if (bytes_escrits == -1) {
        return -1;
    }
    //if (bytes_escrits == -1) return -1; //comprobació si hi ha hagut algun error
    return bytes_escrits; //quantitat de bytes escrits
}

/* Rep a través del socket TCP “connectat” d’identificador “Sck” una      */
/* seqüència de bytes que prové del socket remot amb qui està connectat,  */
/* i l’escriu a “SeqBytes” (que té una longitud de “LongSeqBytes” bytes), */
/* o bé detecta que la connexió amb el socket remot ha estat tancada.     */
/*                                                                        */
/* "SeqBytes" és un vector de chars qualsevol (recordeu que en C, un      */
/* char és un enter de 8 bits) d'una longitud >= LongSeqBytes bytes.      */
/*                                                                        */
/* Retorna:                                                               */
/*  el nombre de bytes rebuts si tot va bé;                               */
/*  0 si la connexió està tancada;                                        */
/* -1 si hi ha error.                                                     */
int TCP_Rep(int Sck, char *SeqBytes, int LongSeqBytes) //Nil
{
    return read(Sck, SeqBytes, LongSeqBytes);
}


/* Rep una línia (fins al delimitador '\n', inclòs) pel socket "Sck".     */
/* Escriu la línia a "Linia" acabada en '\0' (LongMax inclou el '\0').    */
/* Retorna: nombre de bytes de la línia si tot va bé;                     */
/*          0 si la connexió s'ha tancat abans de rebre cap byte;         */
/*         -1 si hi ha error.                                             */
int TCP_RepLinia(int Sck, char *Linia, int LongMax)
{
    int n = 0;
    int r;
    char c;

    while (n < LongMax - 1) {
        r = (int)read(Sck, &c, 1);
        if (r == -1) return -1;
        if (r == 0) {
            if (n == 0) return 0;
            break;
        }
        Linia[n++] = c;
        if (c == '\n') break;
    }
    Linia[n] = '\0';
    return n;
}









/* S’allibera (s’esborra) el socket TCP d’identificador “Sck”; si “Sck”   */
/* està connectat es tanca la connexió TCP que té establerta.             */
/*                                                                        */
/* Retorna:                                                               */
/*  0 si tot va bé;                                                       */
/* -1 si hi ha error.                                                     */
int TCP_TancaSock(int Sck)
{
    if (close(Sck) == -1) return -1;
    return 0;
}

/* Donat el socket TCP d’identificador “Sck”, troba l’adreça d’aquest     */
/* socket, omplint “IPloc” i “portTCPloc” amb respectivament, la seva     */
/* @IP i #port TCP.                                                       */
/*                                                                        */
/* "IPloc" és un "string" de C (vector de chars imprimibles acabat en     */
/* '\0') d'una longitud màxima de 16 chars (incloent '\0').               */
/*                                                                        */
/* Retorna:                                                               */
/*  0 si tot va bé;                                                       */
/* -1 si hi ha error.                                                     */
int TCP_TrobaAdrSockLoc(int Sck, char *IPloc, int *portTCPloc) //Nil
{
    struct sockaddr_in adrloc;
    socklen_t long_adrloc;

    long_adrloc = sizeof(adrloc);

    if (getsockname(Sck, (struct sockaddr *)&adrloc, &long_adrloc) == -1) {
        return -1;
    }

    strcpy(IPloc, inet_ntoa(adrloc.sin_addr));
    *portTCPloc = ntohs(adrloc.sin_port);

    return 0;
}

/* Donat el socket TCP “connectat” d’identificador “Sck”, troba l’adreça  */
/* del socket remot amb qui està connectat, omplint “IPrem” i             */
/* “portTCPrem” amb respectivament, la seva @IP i #port TCP.              */
/*                                                                        */
/* "IPrem" és un "string" de C (vector de chars imprimibles acabat en     */
/* '\0') d'una longitud màxima de 16 chars (incloent '\0').               */
/*                                                                        */
/* Retorna:                                                               */
/*  0 si tot va bé;                                                       */
/* -1 si hi ha error.                                                     */
int TCP_TrobaAdrSockRem(int Sck, char *IPrem, int *portTCPrem) //Nil
{
    struct sockaddr_in adrrem;
    socklen_t long_adrrem;

    long_adrrem = sizeof(adrrem);

    if (getpeername(Sck, (struct sockaddr *)&adrrem, &long_adrrem) == -1) {
        return -1;
    }

    strcpy(IPrem, inet_ntoa(adrrem.sin_addr));
    *portTCPrem = ntohs(adrrem.sin_port);

    return 0;
}

/* Examina simultàniament durant "Temps" (en [ms]) els sockets (poden ser */
/* TCP, UDP i teclat -stdin-) amb identificadors en la llista “LlistaSck” */
/* (de longitud “LongLlistaSck” sockets) per saber si hi ha arribat       */
/* alguna cosa per ser llegida. Si Temps és -1, s'espera indefinidament   */
/* fins que arribi alguna cosa.                                           */
/*                                                                        */
/* "LlistaSck" és un vector d'int d'una longitud d'almenys LongLlistaSck. */
/*                                                                        */
/* Retorna:                                                               */
/*  l'identificador del socket a través del qual ha arribat alguna cosa;  */
/*  -1 si hi ha error;                                                    */
/*  -2 si passa "Temps" sense que arribi res.                             */
int T_HaArribatAlgunaCosaPerLlegir(const int *LlistaSck, int LongLlistaSck, int Temps)
{
    fd_set conjunt;
    struct timeval temps;
    struct timeval *p_temps = NULL;   /* NULL = espera indefinida */
    int descmax = -1;
    int i, n;

    /* Es marquen els sck id de la llista (les posicions a -1 són lliures) */
    FD_ZERO(&conjunt);
    for (i = 0; i < LongLlistaSck; i++) {
        if (LlistaSck[i] == -1) continue;
        if (LlistaSck[i] < 0 || LlistaSck[i] >= FD_SETSIZE) {
            errno = EINVAL;
            return -1;
        }
        FD_SET(LlistaSck[i], &conjunt);
        if (LlistaSck[i] > descmax) descmax = LlistaSck[i];
    }

    /* Llista buida: no hi ha res a escoltar */
    if (descmax == -1) {
        errno = EINVAL;
        return -1;
    }

    if (Temps != -1) {
        temps.tv_sec = Temps / 1000;             /* [ms] -> [s]  */
        temps.tv_usec = (Temps % 1000) * 1000;   /* resta -> [µs] */
        p_temps = &temps;
    }

    n = select(descmax + 1, &conjunt, NULL, NULL, p_temps);
    if (n == -1) return -1;
    if (n == 0) return -2;

    /* select() només deixa marcats els sck id on hi ha alguna cosa */
    for (i = 0; i < LongLlistaSck; i++) {
        if (LlistaSck[i] != -1 && FD_ISSET(LlistaSck[i], &conjunt)) {
            return LlistaSck[i];
        }
    }

    return -1;
}

/* Obté un missatge de text de l'S.O. que descriu l'error produït en      */
/* la darrera crida de sockets TCP, i omple "CodiRes" amb la variable     */
/* errno de l'S.O., un codi identificador d'aquest missatge de text       */
/*                                                                        */
/* Retorna:                                                               */
/*  aquest missatge de text en un "string" de C (vector de chars          */
/*  imprimibles acabat en '\0').                                          */
char *T_ObteTextRes(int *CodiRes)
{
    *CodiRes = errno;
    return strerror(errno);
}

/* Si ho creieu convenient, feu altres funcions EXTERNES                  */

/* Descripció de la funció, dels arguments, valors de retorn, etc.        */
/* int TCP_FuncioExterna(arg1, arg2...)
{
	
} */

/* Definició de funcions INTERNES, és a dir, d'aquelles que es faran      */
/* servir només en aquest mateix fitxer. Les seves declaracions es troben */
/* a l'inici d'aquest fitxer.                                             */

/* Descripció de la funció, dels arguments, valors de retorn, etc.        */
/* int FuncioInterna(arg1, arg2...)
{
	
} */
