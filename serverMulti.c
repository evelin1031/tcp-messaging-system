#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <signal.h>
#include <pthread.h>

//[numéro du port] entre 40000 et 44000
//Ouvrir un tab (serveur)
//Taper "./serverMulti.out [numéro du port]"
//Ouvrir plusieurs autres tab (clients)
//Taper "telnet localhost [numéro du port]"

typedef struct client_data_s{
    int sock;
    pthread_t thread;
}client_data;

int nr_clients;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void init_clients(){
    nr_clients = 0;
}

client_data* alloc_client(int sock){
    client_data* client = (client_data*)malloc(sizeof(client_data));
    if(client == NULL){
        perror("Erreur d'allocation mémoire pour un client");
        return NULL;
    }

    client->sock = sock;
    pthread_mutex_lock(&lock);
    nr_clients++;
    pthread_mutex_unlock(&lock);
    return client;
}

void free_client(client_data* cli){
    if(cli){
        close(cli->sock);
        free(cli);
        pthread_mutex_lock(&lock);
        nr_clients--;
        pthread_mutex_unlock(&lock);
    }
}

void* worker(void* arg){
    client_data* cli = (client_data*)arg;
    if(cli==NULL){
        fprintf(stderr,"Erreur : client_data est NULL\n");
        return NULL;
    }

    char buff[1024];
    ssize_t r;
    char res[1050];

    while((r=read(cli->sock,buff,1023))>0){
        buff[r] = '\0';
        printf("Message reçu: %s",buff);
        snprintf(res,sizeof(res),"Tu as dit : %s",buff);
        write(cli->sock,res,strlen(res));
    }

    if(r<0){
        perror("Erreur de lecture du socket");
    }

    close(cli->sock);
    free_client(cli);
    return NULL;
}

void client_arrived(int sock) {
    client_data* cli = alloc_client(sock) ;
    if(cli==NULL){
        close(sock);
        return;
    }

    int rc=pthread_create(&cli->thread,NULL,worker,(void*)cli);
    if (rc!=0) {
        perror("Échec de la création du thread");
        free_client(cli);
        return;
    }
    printf("Nombre de client(s) actif(s) : %d\n",nr_clients);
}

void listen_port(int port_num){
    int s=socket(PF_INET6,SOCK_STREAM,0); //serveur

    if(s<0){
        perror("socket");exit(1);
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in6 sin;
    memset(&sin,0,sizeof(sin));
    sin.sin6_family=PF_INET6;
    sin.sin6_port=htons(port_num);

    int optval = 1;
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&optval,sizeof(optval));
    
    int r=bind(s,(struct sockaddr *)&sin,sizeof(struct sockaddr_in6));
    if(r<0){
        perror("bind");close(s);exit(1);
    }
    
    r=listen(s,1024);
    if(r<0){
        perror("listen");close(s);exit(1);
    }
    printf("Attente du client\n");
    while(1){
        int sock2=accept(s,NULL,NULL); //client(s)
        if(sock2<0){
            perror("Erreur lors de l'acceptation du client\n");
            continue;
        }
        printf("Client(s) connecté(s)\n");
        client_arrived(sock2);
    }
    close(s);
}

int main(int argc,char *argv[]){
    if(argc!=2){
        printf("Erreur de syntaxe : ./fichier.out [port]\n");
        exit(EXIT_FAILURE);
    }

    int port = atoi(argv[1]);
    if(port<40000 || port>44000){
        fprintf(stderr,"Veuillez choisir un port entre 40000 et 44000\n");
        exit(EXIT_FAILURE);
    }
    
    signal(SIGPIPE,SIG_IGN);
    init_clients();
    listen_port(port);

    return 0;
    
}
