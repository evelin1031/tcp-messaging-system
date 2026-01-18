#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <errno.h>

#define BUFFER_SIZE 1024

//Ici c'est le fichier client (à exéciter dans un terminal) avec ./client.out localhost 40002
//Dans un autre terminal, exécuter ./serverMess.out 40002 (le serveur)
//Taper les commandes : echo [message] / random [nombre] / time / quit / list(ici ça ne marche pas car pas d'alias)
//Taper alias [pseudo]
//Taper les commandes : list / send [pseudo] [texte] (plusieurs fois possible) / recv (dans un autre terminal)

int connect_server(const char *host,const char *port){
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = 0;
    hints.ai_flags = AI_V4MAPPED | AI_ALL | AI_CANONNAME ;

    struct addrinfo *res;
    int rc = getaddrinfo(host,port,&hints,&res);
    if(rc!=0){
        printf("invalid address/port: %s\n",gai_strerror(rc));
        exit(1);
    }

    for(struct addrinfo *ad = res; ad != NULL;ad = ad->ai_next){
        printf("Trying %s\n",ad->ai_canonname);
        int srv_sock = socket(ad->ai_family, ad->ai_socktype, ad->ai_protocol);
        if(srv_sock<0){
            continue;
        }
        if(connect(srv_sock,ad->ai_addr,ad->ai_addrlen)<0){
            perror("connection failed");
            close(srv_sock);
            continue;
        }
        printf("connected %s\n",ad->ai_canonname);
        freeaddrinfo(res);
        return srv_sock;
    }

    freeaddrinfo(res);
    fprintf(stderr, "Erreur : impossible de se connecter\n");
    return -1;
}

int get_response(int sock,char *buffer,size_t len){
    size_t pos = 0;
    while(pos<len-1){
        char c;
        ssize_t recu = recv(sock,&c,1,0);
        if(recu<=0){
            return -1;
        }

        buffer[pos++] = c;
        if(c=='\n'){
            break;
        }
    }
    buffer[pos] = '\0';
    return 0;
}

//fonction write_full de l'exercice précédent
int write_all(int sock,const char *buffer,size_t len) {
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

void speak_to_server(int sock){
    char tab[BUFFER_SIZE];
    char res[BUFFER_SIZE];

    while(1){
        printf(">>> ");
        if(!fgets(tab,BUFFER_SIZE,stdin)){
            break;
        }

        if(strcmp(tab,"q\n")==0 || strcmp(tab,"quit\n")==0){
            break;
        }

        if(write_all(sock,tab,strlen(tab))==-1){
            perror("Erreur d'envoi");
            break;
        }

        char buffer[BUFFER_SIZE];
        int r;
        
        printf("Réponse : ");        

        while((r = recv(sock,buffer,BUFFER_SIZE-1,0))>0){
            buffer[r] = '\0';
            printf("%s",buffer);

            if(r<BUFFER_SIZE-1){
                break;
            }
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage : %s <host> <port>\n", argv[0]);
        return 1;
    }

    int sock = connect_server(argv[1], argv[2]);
    if (sock == -1) return 1;

    speak_to_server(sock);

    close(sock);
    return 0;
}
