#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>

/* portul folosit */
#define PORT 2728
#define MAX_SESSIONS 25
#define MAX_CLIENTS 100

/* codul de eroare returnat de anumite apeluri */
extern int errno;

   long long count = 0;        
   char **words;
   int sd;		//descriptorul de socket 
   struct sockaddr_in players_to_delete[MAX_CLIENTS];
   int delete_count;
   pthread_mutex_t delete_mutex;
   struct sockaddr_in players_to_reset[MAX_CLIENTS];
   int reset_count;
   pthread_mutex_t reset_mutex;

   struct player{

   int player_number;
   int game_number;
   int looked;
   int IN_LOBBY;
   int IN_GAME;
   int delete;
   struct sockaddr_in player_client;
       
  };

  struct GameSession {

  struct player queue[10];
  int session_id;
  int active;
  int player_count;
  int input_ready;
  char input[100];
  pthread_t game_thread;
  pthread_mutex_t input_mutex;
  pthread_cond_t  input_cond;
  struct sockaddr_in curent_player;

  };

  struct GameSession sessions[MAX_SESSIONS];


  /*Lobby functions*/

  void Initialize (struct player v[100],int nr)
  {

    for(int i=0;i<nr;i++)
    {
       v[i].player_number=-1;
       v[i].IN_GAME=0;
       v[i].IN_LOBBY=0;
       v[i].looked=0;
       
                
    }
  }

  void InitializeSessions (struct GameSession v[MAX_SESSIONS],int nr, int k)
  {
      for(int i=0;i<nr;i++)
      {  
         v[i].player_count=0;
         v[i].active=0;
         v[i].session_id=i;
         pthread_mutex_init(&v[i].input_mutex, NULL);
         pthread_cond_init(&v[i].input_cond, NULL);
      }
  }

  void Print (struct player v[100],int nr)
  {
      for(int i=0; i<nr; i++)
      {
        printf("%d ",v[i].player_number);
        printf("%d ",v[i].IN_GAME);
        printf("\n");
      }
  }

  void PrintS(struct GameSession v[MAX_SESSIONS],int nr,int k)
  {
      for(int i=0;i<nr;i++)
      {
         printf("%d ",v[i].active);
         printf("%d ",v[i].session_id);
         printf("%d ",v[i].player_count);
         printf("\n");
      }
  }

  void AddPlayer(struct player v[100],int nr, struct sockaddr_in client_data)
  {
    for(int i=0;i<nr;i++)
    {

        if(v[i].player_number==-1)
        {
            v[i].player_number=i;
            v[i].player_client = client_data;
            v[i].looked=1;
            v[i].IN_LOBBY=1;
            break;
        }
    }

  }

  void AddToQueue(struct player v[100],struct GameSession *session,int j,int k)
  { 
    int i=0;
    session->player_count=k;
    while(k>0 && i<10)
    { 
      //adaugam jucatori in sesiune
      session->queue[i]=v[j];
      session->queue[i].player_number=i;
      session->queue[i].delete=0;
      session->active=1;
      v[j].game_number = session->session_id;
      v[j].IN_GAME = 1; 
      i++;
      j++;
      k--;
      
    }
  }

  void Disconnect(struct player v[], int nr, struct sockaddr_in client_data)
  { 
    int ok=0;
    for (int i = 0; i < nr; i++)
    {
       
        if (v[i].player_number >= 0)
        {
           
            if(v[i].player_client.sin_port == client_data.sin_port && v[i].player_client.sin_addr.s_addr == client_data.sin_addr.s_addr)
            {
                ok=1;             
                for (int j = i; j < nr - 1; j++) 
                {
                     v[j] = v[j + 1];
                }

                v[nr - 1].player_number = -1; 
                v[nr - 1].looked = 0; 
                
                
                              
            }
        }

        if(ok==1)
        break;
     }

     
   }

   
  int IsLooked(struct player v[10],int nr, struct sockaddr_in client_data)
  {
    for(int i=0;i<nr;i++)
    {

        if(v[i].player_number>=0)
        {
          if(v[i].player_client.sin_port == client_data.sin_port && v[i].player_client.sin_addr.s_addr == client_data.sin_addr.s_addr)
          {
           if(v[i].looked==1)
           return 1;
          }

        }
        
    }

     return 0;
  }
   
  int InGame(struct player v[100],int nr, struct sockaddr_in client_data)
  {
    for(int i=0;i<nr;i++)
    {

        if(v[i].player_number>=0)
        {
          if(v[i].player_client.sin_port == client_data.sin_port && v[i].player_client.sin_addr.s_addr == client_data.sin_addr.s_addr)
          {
           if(v[i].IN_GAME==1)
           return 1;
          }

        }
        
    }

     return 0;
  }

  int AvaliblePlayers(struct player v[100],int nr)
  {
    int avalible=0;
    for (int i=0;i<nr;i++)
    {
       if(v[i].IN_GAME==0 && v[i].player_number>=0)
       avalible++;
    }


    return avalible;
  }
   
  int GetFirstAvalible(struct player v[100],int nr)
  {
      for(int i=0;i<nr;i++)
      {
         if(v[i].IN_GAME==0 && v[i].player_number>=0)
           return i;
      }

      return -1;
  }

  int GetFirstSession(struct GameSession v[MAX_SESSIONS],int nr)
  {
     for(int i=0;i<nr;i++)
     {
        if(v[i].active==0)
          return i;
     }

     return -1;
  }
   
       
  int GetGameNumber(struct player v[100],int nr, struct sockaddr_in client_data)
  {
       for(int i=0;i<nr;i++)
      {

        if(v[i].player_number>=0)
        {
          if(v[i].player_client.sin_port == client_data.sin_port && v[i].player_client.sin_addr.s_addr == client_data.sin_addr.s_addr)
          {
           
           return v[i].game_number;
          }

        }
        
      }

     return 0; 
  }
   
  void Reset(struct player v[100],int nr,struct sockaddr_in client_data)
  {
     for(int i=0;i<nr;i++)
      {

        if(v[i].player_number>=0)
        {
          if(v[i].player_client.sin_port == client_data.sin_port && v[i].player_client.sin_addr.s_addr == client_data.sin_addr.s_addr)
          {
           
             v[i].IN_GAME=0;
          }

        }
        
      }
  }
   /*Lobby functions*/

  /*Game functions*/
  
  void unlock(struct player v[10])
  {
    v[0].looked=0;
  }

  int GetFirstId(struct player v[10])
  {
      return v[0].player_number;
  }

   int Exists(struct player v[10],int nr,int id)
  {
     for(int i=0; i<nr; i++)
      {

        if(v[i].player_number>=0)
        {
          if(v[i].player_number==id)
          {
           
           return 1;
          }

        }
        
      }

      return 0;
  }

  int GetPlayerId(struct player v[10],int nr, struct sockaddr_in client_data)
  {
      for(int i=0;i<nr;i++)
      {

        if(v[i].player_number>=0)
        {
          if(v[i].player_client.sin_port == client_data.sin_port && v[i].player_client.sin_addr.s_addr == client_data.sin_addr.s_addr)
          {
           
           return v[i].player_number;
          }

        }
        
      }

     return 0; 
  }


  void next_turn(struct player v[10],int nr)
  {
    struct player copy = v[0];

    for (int i = 0; i < nr - 1; i++) {
        v[i] = v[i+1];
    }

    v[nr-1]=copy;
    v[nr-1].looked=1;
    v[0].looked=0;
    
  }

  int ValidWord(char **words, char *word, long long size)
  {
    long long st = 0, dr = size-1;
    
    while (st <= dr)
    {
        long long m = (st + dr) / 2;

      if(strcmp(word,words[m])==0)
          return 1;
      else
         if(strcmp(word,words[m])>0)
            st= m + 1;
          else
              dr = m - 1;
         
    }

    return 0;
  }

 

int ValidFirstWord(char *word) 
{
    const char* terminators[] = { 
        "bf","ct","ee","ej","ft","gf","gv","ix","lc","lm","ln",
        "mb","mn","nc","nd","ns","nt","ps","rb","rc","rd","rf","rm",
        "rn","rp","rs","rt","sz","tm","tn","tr","tt","up","uu",
        "ux","vn"
    };
    int size = 37;

    size_t len = strlen(word);
    if(len < 2) return 0;  

    char term[3];
    term[0] = word[len-2];
    term[1] = word[len-1];
    

    int st = 0, dr = size-1;
    while(st <= dr)
    {
        int m = (st+dr)/2;
        int cmp = strcmp(term, terminators[m]);
        if(cmp == 0)
            return 1;
        else if(cmp > 0)
            st = m+1;
        else
            dr = m-1;
    }

    return 0;
}



void *Fazan(void *arg)
{
   
    struct GameSession *curent_session = (struct GameSession *)arg;
    int game_over=0;
    int ok=1;
    int first=1;
    int eliminated=0;
    char input_word[100]=" ";
    char thread_response[100];
    char temp[100];
    struct sockaddr_in from;
    strcpy(curent_session->input," ");
    /*printf("%d %d %d\n",curent_session->session_id,curent_session->active,curent_session->player_count);
    for(int i=0;i<curent_session->player_count;i++)
    {
      printf("%d ", curent_session->queue[i].player_number);
      fflush(stdout);
    }*/
    while (game_over==0) 
    {
        if(ok==1)
        {
          unlock(curent_session->queue);
          ok=0;
        }

        pthread_mutex_lock(&curent_session->input_mutex);

        while (curent_session->input_ready == 0 && !game_over) 
        {   
           pthread_cond_wait(&curent_session->input_cond, &curent_session->input_mutex);
                         
        }   
    
        strcpy(input_word, curent_session->input);
        from=curent_session->curent_player;
        curent_session->input_ready = 0;
        pthread_mutex_unlock(&curent_session->input_mutex);

        if(IsLooked(curent_session->queue,curent_session->player_count,from)==0)
        {
          if(first>=1)
          { 
            //primul jucator trebuie sa aleaga o litera
             if(first==1 && strlen(input_word)==1)
             {  
                first++;
                printf("%s\n",input_word);
                strcpy(temp,input_word);
                bzero(thread_response, 100);
                strcpy(thread_response, "111");
                if (sendto(sd,thread_response, 100, 0, (struct sockaddr*) &from, sizeof(from)) <= 0)
	             {
	                perror ("[game_thread]Eroare la sendto() catre client.\n");
	                continue;
	             }
              else
	                 printf ("[game_thread %d]Mesajul a fost trasmis cu succes.\n",curent_session->session_id);
              }
             else{

                if(first==2 && strlen(input_word)>2 && temp[0]==input_word[0] && ValidWord(words,input_word,count)==1)
                {
                  if(ValidFirstWord(input_word)==0)
                    {
                       strcpy(temp,input_word);
                       printf("%s\n",temp);
                       bzero(thread_response, 100);
                       strcpy(thread_response, "111");
                       next_turn(curent_session->queue,curent_session->player_count);
                       first=0;
                       printf("[game_thread %d]Trimitem mesajul inapoi...%s\n",curent_session->session_id,thread_response);
                       if (sendto(sd,thread_response, 100, 0, (struct sockaddr*) &from, sizeof(from)) <= 0)
	                     {
	                        perror ("[game_thread]Eroare la sendto() catre client.\n");
	                        continue;
	                     }
                    else
	                   printf ("[game_thread %d]Mesajul a fost trasmis cu succes.\n",curent_session->session_id);
                    }
                    else{
                    
                          bzero(thread_response, 100);
                          strcpy(thread_response, "010");
                          printf("[game_thread %d]Trimitem mesajul inapoi...%s\n",curent_session->session_id,thread_response);
                          if (sendto(sd,thread_response, 100, 0, (struct sockaddr*) &from, sizeof(from)) <= 0)
	                        {
	                          perror ("[game_thread]Eroare la sendto() catre client.\n");
	                          continue;
	                        }
                      else
	                       printf ("[game_thread %d]Mesajul a fost trasmis cu succes.\n",curent_session->session_id);
                   }          
                }
                else{
                    
                     bzero(thread_response, 100);
                     strcpy(thread_response, "010");
                     printf("[game_thread %d]Trimitem mesajul inapoi...%s\n",curent_session->session_id,thread_response);
                     if (sendto(sd,thread_response, 100, 0, (struct sockaddr*) &from, sizeof(from)) <= 0)
	                   {
	                       perror ("[game_thread]Eroare la sendto() catre client.\n");
	                       continue;
	                   }
                  else
	                   printf ("[game_thread %d]Mesajul a fost trasmis cu succes.\n",curent_session->session_id);
               }  
            
           }       
                          
          }/*first turn logic*/
            else
            {
                if(eliminated==1 && ValidWord(words,input_word,count)==1) 
                {
                   
                  if(ValidFirstWord(input_word)==0)
                  {
                       strcpy(temp,input_word);
                       printf("%s\n",temp);
                       bzero(thread_response, 100);
                       strcpy(thread_response, "111");
                       next_turn(curent_session->queue,curent_session->player_count);
                       eliminated=0;
                       printf("[game_thread %d]Trimitem mesajul inapoi...%s\n",curent_session->session_id,thread_response);
                       if (sendto(sd,thread_response, 100, 0, (struct sockaddr*) &from, sizeof(from)) <= 0)
	                     {
	                        perror ("[game_thread]Eroare la sendto() catre client.\n");
	                        continue;
	                     }
                    else
	                   printf ("[game_thread %d]Mesajul a fost trasmis cu succes.\n",curent_session->session_id);
                  }
                  else{

                       bzero(thread_response, 100);
                      strcpy(thread_response, "010");
                      printf("[game_thread %d]Trimitem mesajul inapoi...%s\n",curent_session->session_id,thread_response);
                     if (sendto(sd,thread_response, 100, 0, (struct sockaddr*) &from, sizeof(from)) <= 0)
	                   {
	                      perror ("[game_thread]Eroare la sendto() catre client.\n");
	                      continue;
	                   }
                      else
	                       printf ("[game_thread %d]Mesajul a fost trasmis cu succes.\n",curent_session->session_id);
                  }
                }

                else

                if(eliminated==0 && temp[strlen(temp)-1]==input_word[1] && temp[strlen(temp)-2]==input_word[0] && ValidWord(words,input_word,count)==1)
                {
                    strcpy(temp,input_word);
                    printf("%s\n",temp);
                    bzero(thread_response, 100);
                    strcat(thread_response, "111");
                    next_turn(curent_session->queue,curent_session->player_count);
                    printf("[game_thread %d]Trimitem mesajul inapoi...%s\n",curent_session->session_id,thread_response);
                   if (sendto(sd,thread_response, 100, 0, (struct sockaddr*) &from, sizeof(from)) <= 0)
	                 {
	                      perror ("[game_thread]Eroare la sendto() catre client.\n");
	                      continue;
	                }
                 else
	                  printf ("[game_thread %d]Mesajul a fost trasmis cu succes.\n",curent_session->session_id);
                 }
                 else{

                  int id=GetPlayerId(curent_session->queue,curent_session->player_count,from);
                  int target_id=(id+1)%curent_session->player_count;
                  bzero(thread_response, 100);
                  strcat(thread_response, "000");

                  pthread_mutex_lock(&delete_mutex);
                  if(curent_session->queue[id].delete==0)
                  {
                    if(delete_count<MAX_CLIENTS)
                    { 
                      players_to_delete[delete_count] = from;
                      delete_count++;
                      curent_session->queue[id].delete = 1;
                    }
                  }
                  pthread_mutex_unlock(&delete_mutex);

                  if (sendto(sd,thread_response, 100, 0, (struct sockaddr*) &from, sizeof(from)) <= 0)
	                {
	                      perror ("[game_thread]Eroare la sendto() catre client.\n");
	                      continue;
	                }
                 else
	                  printf ("[game_thread %d]Mesajul a fost trasmis cu succes.\n",curent_session->session_id);
                  
                   Disconnect(curent_session->queue,curent_session->player_count,from);
                   curent_session->player_count--;
                   eliminated=1;
                   if(curent_session->player_count>1)
                   {  
                      while(Exists(curent_session->queue,curent_session->player_count,target_id)==0)
                      {
                        if(target_id==curent_session->player_count)
                           target_id=1;
                        else
                           target_id++;
                     }
              
                      if(GetFirstId(curent_session->queue)==target_id)
                      {
                        unlock(curent_session->queue);
                      }

                     while(GetFirstId(curent_session->queue)!=target_id)
                     { 
                          next_turn(curent_session->queue,curent_session->player_count); 
                     } 
                   }

                }
            }/*general turn logic*/
        }
        else
        {
            bzero(thread_response, 100);
            strcpy(thread_response, "011");
            if (sendto(sd,thread_response, 100, 0, (struct sockaddr*) &from, sizeof(from)) <= 0)
	          {
	            perror ("[game_thread]Eroare la sendto() catre client.\n");
	            continue;
	          }
            else
	             printf ("[game_thread %d]Mesajul a fost trasmis cu succes.\n",curent_session->session_id);
        }

        if(curent_session->player_count==1)
        {   
            printf("[game_thread %d]Jocul s-a terminat!\n",curent_session->session_id); 
            int id=GetFirstId(curent_session->queue);
            pthread_mutex_lock(&reset_mutex);  
            if(reset_count<MAX_CLIENTS)
            { 
                players_to_reset[reset_count] = curent_session->queue[id].player_client;
                reset_count++;
                     
            }
            pthread_mutex_unlock(&reset_mutex);
    
            game_over=1;
        }
    
   }/*end while*/

    pthread_detach(pthread_self());
    return NULL;
}



/*Game functions*/

int main ()
{
  struct sockaddr_in server;	// structura folosita de server
  struct sockaddr_in client;	
  char msg[100];		//mesajul primit de la client 
  char msgrasp[100]=" ";  
  int k=0;	//numarul de clienti conectati
  int nr_of_players;
  int nr_of_clients=MAX_CLIENTS;
  int nr_of_sessions=MAX_SESSIONS;
  struct player Players[100]; 
  FILE *fptr;
  FILE *fptr1;
  
  if((fptr=fopen("config.txt","r"))==NULL)
  {
     perror ("Eroare la deschiderea fisierului.\n");
  }

  if (fscanf(fptr, "%d", &nr_of_players) != 1)
  { 
    perror("Eroare la citire.\n");
  }

    if((fptr1=fopen("dictionar.txt","r"))==NULL)
    {
      perror ("Eroare la deschiderea fisierului.\n");
    }  

    size_t capacity = 1024;  
    
    words = malloc(capacity * sizeof(char *));
    if (!words) {
    perror("malloc");
    return 1;
    }

    char buffer[128];

    while (fgets(buffer, sizeof(buffer), fptr1)) {

    buffer[strcspn(buffer, "\n")] = 0;  
    if (buffer[strlen(buffer)-1] == '\r') {
    buffer[strlen(buffer)-1] = 0;
  }

    if (count == capacity) {
        capacity *= 2;
        char **tmp = realloc(words, capacity * sizeof(char *));
        if (!tmp) {
            perror("realloc");
            return 1;
        }
        words = tmp;
    }

    words[count] = strdup(buffer);
    if (!words[count]) {
        perror("strdup");
        return 1;
    }

    count++;
 }



   Initialize(Players,nr_of_clients);
   InitializeSessions(sessions,nr_of_sessions,nr_of_players);
   pthread_mutex_init(&delete_mutex, NULL);
   pthread_mutex_init(&reset_mutex, NULL);
   //Print(Players,nr_of_clients);
   //printf("\n");
   //PrintS(sessions,nr_of_sessions,nr_of_players);
   
   /*for(long long i=0;i<count;i++)
    {
        printf("%lld %s\n",i,words[i]);
    }*/


  /* crearea unui socket */
  if ((sd = socket (AF_INET, SOCK_DGRAM, 0)) == -1)
    {
      perror ("[server]Eroare la socket().\n");
      return errno;
    }

  /* pregatirea structurilor de date */
  bzero (&server, sizeof (server));
  bzero (&client, sizeof (client));
  
  /* umplem structura folosita de server */
  /* stabilirea familiei de socket-uri */
    server.sin_family = AF_INET;	
  /* acceptam orice adresa */
    server.sin_addr.s_addr = htonl (INADDR_ANY);
  /* utilizam un port utilizator */
    server.sin_port = htons (PORT);
  
  /* atasam socketul */
  if (bind (sd, (struct sockaddr *) &server, sizeof (struct sockaddr)) == -1)
    {
      perror ("[server]Eroare la bind().\n");
      return errno;
    }

  
  /* servim in mod iterativ clientii... */
    while (1)
    {
      int msglen;
      int length = sizeof (client);
      int valid=0;
      
      printf ("[server]Astept la portul %d...\n",PORT);
      fflush (stdout);

      bzero (msg, 100);
      
      /* citirea mesajului primit de la client */
      if ((msglen = recvfrom(sd, msg, 100, 0,(struct sockaddr*) &client, &length)) <= 0)
	    {
	      perror ("[server]Eroare la recvfrom() de la client.\n");
	      return errno;
	    }
      
       msg[strcspn(msg, "\n")] = 0;   // scoate '\n'
        if (msg[strlen(msg)-1] == '\r') 
                 msg[strlen(msg)-1] = 0;

      printf ("[server]Comanda a fost receptionata...%s\n", msg);

     
	
      if(InGame(Players,nr_of_clients,client)==0)
      { 
        //daca clientul nu e intr-o sesiune tratam comenzile de lobby
        
      
        if(strcmp(msg,"quit")==0)
        {
           if(IsLooked(Players,nr_of_clients,client)==0)//daca NU e in lobby
           {
            /*pregatim mesajul de raspuns */
             bzero(msgrasp, 100);
             strcat(msgrasp, "000");
             valid=1;
             printf("%d\n",k);
             //strcat(msgrasp, msg);
             printf("[server]Trimitem mesajul inapoi...%s\n",msgrasp);
             /* returnam mesajul clientului */
             if (sendto(sd, msgrasp, 100, 0, (struct sockaddr*) &client, length) <= 0)
	           {
	              perror ("[server]Eroare la sendto() catre client.\n");
	              continue;		/* continuam sa ascultam */
	           }
          else
	            printf ("[server]Mesajul a fost trasmis cu succes.\n");
           }
           else{

            /*pregatim mesajul de raspuns */
             bzero(msgrasp, 100);
             strcat(msgrasp, "000");
             valid=1;
             Disconnect(Players,k,client);
             k--;
             printf("%d\n",k);
             //strcat(msgrasp, msg);
             printf("[server]Trimitem mesajul inapoi...%s\n",msgrasp);
             /* returnam mesajul clientului */
             if (sendto(sd, msgrasp, 100, 0, (struct sockaddr*) &client, length) <= 0)
	           {
	              perror ("[server]Eroare la sendto() catre client.\n");
	              continue;		/* continuam sa ascultam */
	           }
          else
	            printf ("[server]Mesajul a fost trasmis cu succes.\n");

           }
        }
    
        
        if(strcmp(msg,"connect")==0 && IsLooked(Players,nr_of_clients,client)==0)
        {
           /*pregatim mesajul de raspuns */
           valid=1;
           bzero(msgrasp, 100);
           strcat(msgrasp, "100");
           //strcat(msgrasp, msg);
           printf("[server]Trimitem mesajul inapoi...%s\n",msgrasp);
           k++;
           printf("%d\n",k);
           AddPlayer(Players,nr_of_clients,client);
           /* returnam mesajul clientului */
           if (sendto(sd, msgrasp, 100, 0, (struct sockaddr*) &client, length) <= 0)
	         {
	           perror ("[server]Eroare la sendto() catre client.\n");
	           continue;		/* continuam sa ascultam */
	         }
          else
	         printf ("[server]Mesajul a fost trasmis cu succes.\n");
        }

        if(valid==0)
        {
          /*pregatim mesajul de raspuns */
           bzero(msgrasp, 100);
           strcat(msgrasp, "001");
           
           printf("[server]Trimitem mesajul inapoi...%s\n",msgrasp);
           if (sendto(sd, msgrasp, 100, 0, (struct sockaddr*) &client, length) <= 0)
	         {
	           perror ("[server]Eroare la sendto() catre client.\n");
	           continue;		/* continuam sa ascultam */
	         }
          else
	         printf ("[server]Mesajul a fost trasmis cu succes.\n");
        }         
          
        if(AvaliblePlayers(Players,nr_of_clients)>=2)
            printf("Avem %d jucatori valabili\n",AvaliblePlayers(Players,nr_of_clients));
          else
           if(AvaliblePlayers(Players,nr_of_clients)==1)
              printf("Avem un jucator valabil\n");

          if(k>=nr_of_players)
          {  
             if(AvaliblePlayers(Players,nr_of_clients)>=nr_of_players)
             {    
                 //daca avem suficienti jucatori cream o noua sesiune de joc
                
                 printf ("[server]Avem nr necesar de jucatori!\n");
                 int s=GetFirstSession(sessions,nr_of_sessions);
                 AddToQueue(Players,&sessions[s],GetFirstAvalible(Players,nr_of_clients),nr_of_players);
                 pthread_create(&sessions[s].game_thread, NULL, Fazan, &sessions[s]);
                 printf("Session %d active=%d players=%d\n",sessions[s].session_id,sessions[s].active, sessions[s].player_count);  
                 //Print(Players,nr_of_players); 
             }
          
          }       
        
      }  /*Lobby logic*/
      else{
 
        //clietnul este in sesiune deci vom transmite thread-ului de joc mesajul trimis
        //printf ("[server]Am ajuns cu succes in game logic\n");
        int s=GetGameNumber(Players,nr_of_clients,client);
        //printf("%d\n",s);
        pthread_mutex_lock(&sessions[s].input_mutex);
        strcpy(sessions[s].input, msg);
        sessions[s].curent_player=client;
        sessions[s].input_ready = 1;
        pthread_cond_signal(&sessions[s].input_cond);
        pthread_mutex_unlock(&sessions[s].input_mutex);

        pthread_mutex_lock(&delete_mutex);
        for (int i = 0; i < delete_count; i++) 
        {
           Disconnect(Players, nr_of_clients, players_to_delete[i]);
           k--;
        }
        
        delete_count = 0;
        pthread_mutex_unlock(&delete_mutex);

         pthread_mutex_lock(&reset_mutex);
         //printf("Resetam starea castigatorului\n");
         for (int i = 0; i < reset_count; i++) 
         {
            Reset(Players,nr_of_clients,players_to_reset[i]);
            bzero(msgrasp, 100);
            strcat(msgrasp, "110");
            printf("[server]Trimitem mesajul inapoi...%s\n",msgrasp);
            /* returnam mesajul clientului */
            if (sendto(sd, msgrasp, 100, 0, (struct sockaddr*) &client, length) <= 0)
	          {
	             perror ("[server]Eroare la sendto() catre client.\n");
	             continue;		/* continuam sa ascultam */
	          }
          else
	            printf ("[server]Mesajul a fost trasmis cu succes.\n");
            
         }
        reset_count = 0;
         pthread_mutex_unlock(&reset_mutex);


      } /*Game logic*/

        for(int i=0;i<k;i++)
        {
           printf("%d %d ",Players[i].player_number,Players[i].IN_GAME);
        }
        printf("\n");


    }				/* while */
}				/* main */


