#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <signal.h>
#include <pthread.h>
#include <time.h>
#include <ctype.h>
#include <netdb.h>

#define BUFSIZE 1024

//[numéro du port] entre 40000 et 44000
//Ouvrir un tab (serveur)
//Taper "./server_reverseDNS.out [numéro du port]"
//Ouvrir plusieurs autres tab (clients)
//Taper "telnet [adresse] [numéro du port]"
//Taper les commandes : echo [message] / random [nombre] / time / quit / list(ici ça ne marche pas car pas d'alias)
//Taper alias [pseudo]
//Taper les commandes : list / send [pseudo] [texte] (plusieurs fois possible) / recv (dans un autre terminal)

typedef struct client_data_s{
    int sock;
    pthread_t thread;
    struct client_data_s *next;
    char alias[9];
    char *mbox;
}client_data;

client_data *first,*last;
int nr_clients;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void init_clients(){
    nr_clients = 0;
    first = last = NULL;
}

client_data* alloc_client(int sock){
    client_data* client = (client_data*)malloc(sizeof(client_data));
    if(client == NULL){
        perror("Erreur d'allocation mémoire pour un client");
        return NULL;
    }

    client->sock = sock;
    client->next = NULL;
    client->alias[0] = '\0';
    client->mbox = NULL;
    pthread_mutex_lock(&lock);

    if(last == NULL){
        first = last = client;
    }
    else{
        last->next = client;
        last = client;
    }

    nr_clients++;
    pthread_mutex_unlock(&lock);
    return client;

}

void free_client(client_data* cli){
    if(cli){
        close(cli->sock);

        pthread_mutex_lock(&lock);
        client_data *prev = NULL,*cur = first;
        while(cur){
            if(cur==cli){
                if(prev){
                    prev->next = cur->next;
                }
                else{
                    first = cur->next;
                }
                if(cur==last){
                    last = prev;
                }
                if(cur->mbox){
                    free(cur->mbox);
                }
                free(cur);
                nr_clients--;
                break;
            }
            prev = cur;
            cur = cur->next;
        }
        pthread_mutex_unlock(&lock);
    }
}

int valid_alias(char* alias){
    int len = strlen(alias);
    if(len<1 || len>8){
        return 0;
    }
    for(int i=0;i<len;i++){
        if(!isalnum(alias[i])){
            return 0;        
        }
    }
    return 1;   
}

client_data* search_client(char* alias){
    pthread_mutex_lock(&lock);
    client_data* cur = first;
    while(cur){
        if(strcmp(cur->alias,alias)==0){
            pthread_mutex_unlock(&lock);
            return cur;
        }
        cur = cur->next;
    }
    pthread_mutex_unlock(&lock);
    return NULL;
}

int get_question(int sock,char *buf,int *plen,char* question){
    int n=-1;
    while(*plen<BUFSIZE){
        char* pos=memchr(buf,'\n',*plen);
        if(pos!=NULL){
            n=pos-buf+1;
            break;
        }

        int rc=read(sock,buf+*plen,BUFSIZE-*plen);
        if(rc<=0){
            return -1;
        }
        *plen+=rc;
    }
    if(n>=0){
        memcpy(question,buf,n);
        if(question[n-2]=='\r'){
            question[n-2]='\0';
        }
        else{
            question[n-1]='\0';
        }
        if(n<*plen){
            memmove(buf,buf+n,*plen-n);
        }
        *plen-=n;
        return n;
    }
    return -1;
}

int do_echo(char *args,char *resp){
    snprintf(resp,BUFSIZE,"ok : %s\n",args);
    return 0;
}

int do_rand(char *args,char *resp){
    int max = args ? atoi(args):RAND_MAX;
    snprintf(resp,BUFSIZE,"ok : %d\n",rand()%max);
    return 0;
}

int do_time(char *resp){
    time_t t = time(NULL);
    snprintf(resp,BUFSIZE,"ok : %s\n",ctime(&t));
    return 0;
}

int do_quit(char *resp,client_data *cli){
    if(strlen(cli->alias)>0){
        snprintf(resp,BUFSIZE,"[%s disconnected]\n",cli->alias);
    }
    else{
        snprintf(resp,BUFSIZE,"[server disconnected]\n");
    }
    return 0;
}

int do_list(char *resp){
    pthread_mutex_lock(&lock);
    char *ptr = resp;
    ptr += sprintf(ptr,"ok : Liste des client(s) connecté(s):\n");
    
    client_data *cur = first;
    while(cur){
        if(strlen(cur->alias)>0){
            ptr += sprintf(ptr,"%s ",cur->alias);
        }
        cur = cur->next;
    }

    ptr += sprintf(ptr,"\n");
    pthread_mutex_unlock(&lock);
    return 0;
}

void do_alias(client_data* cli,char* alias){
    if(!valid_alias(alias)){
        write(cli->sock,"fail alias invalid\n",19);
        return;
    }
    if(search_client(alias)){
        write(cli->sock,"fail alias unavailable\n",23);
        return;
    }
    strcpy(cli->alias,alias);
    write(cli->sock,"ok :\n",5);
}

void do_send(client_data* sender,client_data* receiver,char* contents){
    char buf[BUFSIZE];
    snprintf(buf,BUFSIZE,"%s : %s\n",sender->alias,contents);

    int old_len = receiver->mbox ? strlen(receiver->mbox):0;
    int new_len = old_len+strlen(buf)+1;

    char *new_box = malloc(new_len);
    if(!new_box){
        write(sender->sock,"fail\n", 5);
        return;
    }

    if(receiver->mbox){
        strcpy(new_box,receiver->mbox);
        strcat(new_box,buf);
        free(receiver->mbox);
    }
    else{
        strcpy(new_box,buf);
    }

    receiver->mbox = new_box;
}

void do_recv(client_data* cli){
    if(!cli->mbox){
        write(cli->sock,"Boîte aux lettres vide\n",24);
        return;
    }

    char *newline = strchr(cli->mbox,'\n');
    if(!newline){
        write(cli->sock,cli->mbox,strlen(cli->mbox));
        free(cli->mbox);
        cli->mbox = NULL;
        return;
    }

    int msg_len = newline - cli->mbox+1;
    write(cli->sock, cli->mbox, msg_len);

    if(cli->mbox[msg_len]!='\0') {
        char *rest = strdup(cli->mbox+msg_len);
        free(cli->mbox);
        cli->mbox = rest;
    }
    else{
        free(cli->mbox);
        cli->mbox = NULL;
    }
}

int eval_quest(char *question,char *resp,client_data* cli){
    resp[0] = '\0';
    char *cmd = strsep(&question," ");
    char *args=question;
    int anonyme = strlen(cli->alias)==0;

    if(!cmd || strlen(cmd)==0){
        snprintf(resp,BUFSIZE,"fail empty command\n");
        return 0;
    }
    
    if(anonyme && (strcmp(cmd,"list")==0 || strcmp(cmd,"send")==0 || strcmp(cmd,"recv")==0)){
        snprintf(resp,BUFSIZE,"fail unauthorized\n");
        return 1;
    }

    if(strcmp(cmd,"echo")==0){
        return do_echo(args,resp);
    }
    else if(strcmp(cmd,"random")==0){
        return do_rand(args,resp);
    }
    else if(strcmp(cmd,"time")==0){
        return do_time(resp);
    }
    else if(strcmp(cmd,"quit")==0){
        return do_quit(resp,cli);
    }
    else if(strcmp(cmd,"list")==0){
        return do_list(resp);
    }
    else if(strcmp(cmd,"alias")==0){
        if(!args || strlen(args) == 0){
        snprintf(resp,BUFSIZE,"fail : alias manquant\n");
        return 1;
        }
        do_alias(cli,args);
        return 1;
    }

    else if(strcmp(cmd,"send")==0){
    char *receiver_name = strsep(&args, " ");
    if(!receiver_name || !args){
        snprintf(resp,BUFSIZE,"fail invalid syntax\n");
        return 1;
    }
    client_data *dest = search_client(receiver_name);
    if(!dest){
        snprintf(resp,BUFSIZE,"fail unknown user\n");
        return 1;
    }
    do_send(cli,dest,args);
    snprintf(resp,BUFSIZE, "ok : message envoyé\n");
    return 1;
    }

    else if(strcmp(cmd,"recv")==0){
        do_recv(cli);
        return 1;
    }
    else{
        snprintf(resp,BUFSIZE,"fail unknown command '%s'\n",cmd);
        return 0;
    }
}

int write_full(int sock,char *buffer,size_t len) {
    size_t sent=0;
    while(sent<len){
        ssize_t r=write(sock,buffer+sent,len-sent);
        if(r<=0){
            return -1;
        }
        sent+=r;
    }
    return 0;
}

void* worker(void* arg){
    client_data* cli = (client_data*)arg;
    if(cli==NULL){
        fprintf(stderr,"Erreur : client_data est NULL\n");
        return NULL;
    }

    char question[BUFSIZE],response[BUFSIZE],buf[BUFSIZE];
    int len=0;

    while(1){
        if(get_question(cli->sock,buf,&len,question)<0){
            break; /* erreur: on deconnecte le client */
        }
        if(eval_quest(question,response,cli)==0 && strcmp(question,"quit")==0){
            write_full(cli->sock,response,strlen(response));
            break; /* erreur: on deconnecte le client */
        }
        if(write_full(cli->sock,response,strlen(response))<0){
            perror("could not send message;\n");
            break; /* erreur: on deconnecte le client */
        }
    }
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
        perror("Échec de la création du thread\n");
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
    
    r=listen(s,BUFSIZE);
    if(r<0){
        perror("listen");close(s);exit(1);
    }
    printf("Attente du client\n");

    while(1){
        struct sockaddr_in6 addr;
        socklen_t addr_len = sizeof(addr);

        int sock2 = accept(s,(struct sockaddr *)&addr,&addr_len);
        if(sock2<0){
            perror("Erreur lors de l'acceptation du client\n");
            continue;
        }

        char buf[NI_MAXHOST];
        if(getnameinfo((struct sockaddr *)&addr,addr_len,buf,sizeof(buf),NULL,0,0)==0){
            printf("Connexion entrante de %s\n",buf);
        }
        else{
            printf("Connexion entrante (nom inconnu)\n");
        }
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
