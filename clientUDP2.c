/* cliTCPIt.c - Exemplu de client UDP
   Trimite un nume la server; primeste de la server "Hello nume".
         
   Autor: Lenuta Alboaie  <adria@info.uaic.ro> (c)
*/
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <netdb.h>
#include <string.h>

/* codul de eroare returnat de anumite apeluri */
extern int errno;

/* portul de conectare la server*/
int port;

int main (int argc, char *argv[])
{
  int sd;			// descriptorul de socket
  struct sockaddr_in server;	// structura folosita pentru conectare 
  char msg[100];		// mesajul trimis
  char cmsg[100];   //copie la mesajul trimis
  int msglen=0,length=0;
  int quit=0;


  /* exista toate argumentele in linia de comanda? */
  if (argc != 3)
    {
      printf ("Sintaxa: %s <adresa_server> <port>\n", argv[0]);
      return -1;
    }

  /* stabilim portul */
  port = atoi (argv[2]);

  /* cream socketul */
  if ((sd = socket (AF_INET, SOCK_DGRAM, 0)) == -1)
    {
      perror ("Eroare la socket().\n");
      return errno;
    }

  /* umplem structura folosita pentru realizarea dialogului cu serverul */
  /* familia socket-ului */
  server.sin_family = AF_INET;
  /* adresa IP a serverului */
  server.sin_addr.s_addr = inet_addr(argv[1]);
  /* portul de conectare */
  server.sin_port = htons (port);

  while(quit==0)
  {
    /* citirea mesajului */
    bzero (msg, 100);
    printf ("[client]Introduceti o comanda: ");
    fflush (stdout);
    read (0, msg, 100);
    strcpy(cmsg," ");
    strcpy(cmsg,msg);
  
     /* trimiterea mesajului la server */
     length=sizeof(server);
    if (sendto (sd, msg, 100,0, (struct sockaddr*)&server, length) <= 0)
    {
      perror ("[client]Eroare la sendto() spre server.\n");
      return errno;
    }

      /* citirea raspunsului dat de server 
     (apel blocant pina cind serverul raspunde) */
    if ( (msglen=recvfrom (sd, msg, 100,0,(struct sockaddr*)&server, &length)) < 0)
    {
      perror ("[client]Eroare la recvfrom() de la server.\n");
      return errno;
    }
     /* afisam mesajul primit */
     printf ("[client]Mesajul primit este: %s\n", msg);

     if(strcmp(msg,"000")==0)
     {  
        printf ("[client]:Sesiunea s-a incheiat! %s\n");
        quit=1;
       
     }

     if(strcmp(msg,"100")==0)
     {
        
        printf ("[client]:Conectat! %s\n");
     }

     if (strcmp(msg, "001") == 0) 
      {
    
         if (strcmp(cmsg, "quit\n") == 0) 
         {
            printf("[client]: Eroare! Nu poti iesi acum din joc! (Server code 001)\n");
         }
    
    
       else if (strstr(cmsg, "connect")) 
       {
        printf("[client]: Eroare! Nu te poti conecta de 2 ori! (Server code 001)\n");
       }
        
      else
      {
           printf("[client]: Eroare! Comanda invalida! (Server code 001).\n");
      }
   }
     if(strcmp(msg,"110")==0)
     {
        
        printf ("[client]:Felicitari!Ai castigat!%s\n");
     }

     if(strcmp(msg,"111")==0)
     {
        
        printf ("[client]:Cuvant valid!%s\n");
     }

     if(strcmp(msg,"011")==0)
     {
        
        printf ("[client]:Nu e randul tau!%s\n");
     }

     if(strcmp(msg,"010")==0)
     {            
         
        printf("[client]: Eroare! Ai introdus un cuvant invalid sau unul de inchidere! (Server code 010)\n");
         
     }
  }
  /* inchidem socket-ul, am terminat */
  close (sd);
}