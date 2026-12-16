#include "minimake.h"

// Désolé Mr Maffart !

void print_node(struct nodeQueue* n){
    for (int i =0;i<n->num;i++){

    
        switch(n->queue[i]->type) {
            case RULE:
                printf("Regle : %s\n", n->queue[i]->content);
                break;
            case EXEC:
                printf("Commande: %s\n", n->queue[i] -> content);
                break;
            case DEP:
                printf("Dependance : %s\n", n ->queue[i]->content);
                break;
            default:
                fprintf(stderr,"Type inconnu\n");
                break;
    
        }    
    }
}
void print_var(struct nodeQueue* q){
    for (int i =0;i<q->num;i++){
        printf("%s = %s",q->queue[i]->content,q->queue[i]->children[0]->content);
    }
}

char* trim(char* s, size_t len, size_t* out_len){
    while (*s && isspace((unsigned char)*s)){
        s++; 
        len--;
    }
    
    while ( len> 0 && isspace((unsigned char)s[len - 1])){
        len--;
    }
    *out_len = len;
    return s;
}
void destroy_node(struct node* n ){
    
    for (int i=0;i< n->num_children;i++){
        destroy_node(n->children[i]);
    }
    free(n->children);
    free(n->content);
    free(n);
}
void destroy_queue(struct nodeQueue** q){
    for (int i=0; i<(*q)->num;i++){
        destroy_node((*q)->queue[i]);
    }
    free((*q)->queue);
    free(*q);
}
char* exec_trim(char* s, size_t len, size_t* out_len){
    while (*s && isspace((unsigned char)*s)){
        s++; 
        len--;
    }
    if (len >0 && s[len - 1]=='\n'){
        len--;
    }
    *out_len = len;
    return s;
}

char* replace(struct node* var, char* string)
{
    if (!var || !string)
        return string;

    char pattern[1024];
    snprintf(pattern, sizeof(pattern), "${%s}", var->content);

    char* pos;

    while ((pos=strstr(string, pattern)) != NULL)
    {
        size_t old_len = strlen(string);
        size_t pat_len = strlen(pattern);
        size_t val_len = strlen(var->children[0]->content);

        size_t prefix_len = pos - string;
        size_t suffix_len = old_len - prefix_len - pat_len;

        size_t new_len = prefix_len + val_len + suffix_len;

        char* new_str = malloc(new_len + 1);
        if (!new_str)
            return string;

        memcpy(new_str, string, prefix_len);
        memcpy(new_str + prefix_len, var->children[0]->content,val_len);
        memcpy(new_str + prefix_len + val_len,pos + pat_len,suffix_len);

        new_str[new_len] = '\0';
        free(string);
        string = new_str;
    }

    return string;
}


char* clear_p(char* string){
    char* start;

    while ((start = strstr(string, "${")) != NULL){
        char* end = strchr(start, '}');
        if (!end)
            break;

        memmove(start,end + 1,strlen(end + 1) + 1);
    }

    return string;
}

struct node* create_node(char* line){
    if (!line){
        
        return NULL;
    }

    
    long int len = strlen(line);

    if (line[0] == '\t') {
    
        struct node* elt = calloc(1, sizeof(struct node));
        elt->type =EXEC;
        size_t lenout;
        size_t len = strlen(line+1);
        char* new = exec_trim(line+1,len,&lenout);
        //printf("lenout=%zu new=[%.*s]\n", lenout, (int)lenout, new);

        elt->content = malloc(sizeof(char) * (lenout + 1));

        strncpy(elt->content,new,lenout);
        elt->content[lenout]='\0';
        return elt;
    }


    if (strchr(line,':')){

        struct node* leaf = calloc(1, sizeof(struct node));

        char* ptr=strchr(line,':');
        leaf->type = RULE;
        leaf->content = malloc((ptr-line+1) * sizeof(char));
        strncpy(leaf->content,line,ptr-line);
        leaf->content[ptr-line]='\0';


        if (len > ptr-line +1){
            char *token;
            char **liste = NULL;
            char *elem;
            size_t i = 0;

            token = strtok(ptr+1," \n");


            while (token) {
                liste = realloc(liste, sizeof(char *) * (i + 1));
                elem = malloc(sizeof(char) * (strlen(token) + 1));
                strcpy(elem,token);
                liste[i] = elem;
                i++;
                token = strtok(NULL, " \n");
            }
            for (size_t u =0;u<i;u++){
                struct node* child;
                leaf->num_children +=1;
                leaf->children = realloc(leaf->children,(leaf->num_children+1)* sizeof(struct node*));
                
                leaf->children[u]= calloc(1, sizeof(struct node));
                child = leaf->children[u];
                child->type = DEP;
                child->content = malloc((strlen(liste[u])+1)*sizeof(char));
                strcpy(child->content,liste[u]);

                
            }
        for (size_t u = 0; u < i; u++) free(liste[u]);
        free(liste);
        return leaf;
        }
    }
    

    if (strchr(line,'=')){

        struct node* elt = calloc(1,sizeof(struct node));
        struct node* child = calloc(1,sizeof(struct node));

        char* ptr=strchr(line,'=');
        
        
        elt->type = VAR;
        child->type = DEP;

        size_t llen;
        char* lhs = trim(line, ptr - line, &llen);
        elt->content = malloc(llen + 1);
        strncpy(elt->content, lhs, llen);
        elt->content[llen] = '\0';

        size_t rlen;

        char* rhs = trim(ptr + 1, strlen(ptr + 1), &rlen);
        child->content = malloc(rlen + 1);

        strncpy(child->content, rhs, rlen);
        child->content[rlen] = '\0';

        elt->children    = calloc(1, sizeof(struct node*));
        elt->children[0] = child;
        elt->num_children = 1;
    
        // q->queue = realloc(q->queue,((q->num) +1)*sizeof(struct var*));
        // q->queue[q->num]=elt;
        // q->num++;
        return elt;
    }

    
    
    long int i =0;
    
    while (i<len && isspace(line[i])){
        if (line[i]=='\n'){
            struct node* elt = calloc(1,sizeof(struct node));
            elt->type = EMPTY;
            return elt;
        }else{
            return NULL;
        }
    }

    return NULL;

    
}

int expand_print(struct nodeQueue** varQueue){
   
    struct nodeQueue* vq = *varQueue;
    for (int i=0;i<vq->num;i++){
        for (int j = i;j<vq->num;j++){
            vq->queue[j]->children[0]->content=replace(vq->queue[i],vq->queue[j]->children[0]->content);
        }
    }
    for (int i = 0;i<vq->num;i++){
        clear_p(vq->queue[i]->children[0]->content);
    }
    return 0;
}
int expand(struct nodeQueue** varQueue){

    struct nodeQueue* vq = *varQueue;
    for (int i=0;i<vq->num;i++){
        for (int j = i;j<vq->num;j++){
            vq->queue[j]->children[0]->content=replace(vq->queue[i],vq->queue[j]->children[0]->content);
        }
    }
    for (int i=0;i<vq->num;i++){
        clear_p(vq->queue[i]->children[0]->content);
    }
    return 0;
}

int expand_node(struct node* n,struct nodeQueue** varQueue){
    struct nodeQueue* vq = *varQueue;
    for (int i=0;i<vq->num;i++){
        n -> content = replace( vq-> queue[i], n -> content);
    }
    clear_p(n-> content);

    int write = 0;

    for (int i = 0; i <n->num_children;i++){
        expand_node(n->children[i], varQueue);

        if ( n->children[i]->type==DEP &&strlen(n -> children[i]-> content) == 0) {

            destroy_node(n->children[i]);


            continue;
            }

        n->children[write++ ] =n-> children[i];
    }

    n->num_children = write;
    return 0;
}


int openAndParse(char* file,struct nodeQueue** nodeQueue,struct nodeQueue** varQueue){

    *varQueue = calloc(1,sizeof(struct nodeQueue));
    *nodeQueue = calloc(1,sizeof(struct nodeQueue));
    struct nodeQueue* nq = *nodeQueue;
    struct nodeQueue* vq = *varQueue;


    FILE* f = fopen(file,"r");
    if (!f) {
        return -1;
    }
    char* line = NULL;
    size_t size = 0;
    struct node* cur_node=NULL;
    struct node* pre_node=NULL;


    while (getline(&line, &size, f) != -1){
        
        cur_node = create_node(line);
        if (!cur_node) continue;




        if (cur_node->type == RULE ){
            
            nq->queue = realloc(nq->queue,(nq->num+1)*sizeof(struct node*));
            nq->queue[nq->num] = cur_node;
            nq->num++;

            pre_node = cur_node;
            

        }else if (cur_node->type==EXEC){
            
            if (pre_node && pre_node->type == RULE){
                
                pre_node->children = realloc(pre_node->children, ((pre_node->num_children)+1)*sizeof(struct node*));

                pre_node ->children[pre_node->num_children] = cur_node;
                pre_node->num_children ++;
            }else{
                printf("minimake: *** command outside of rule");
            }


        }else if (cur_node-> type == VAR){
            vq->queue = realloc(vq->queue,(vq->num+1)*sizeof(struct node*));
            vq->queue[vq->num]=cur_node;
            vq->num++;

            pre_node = cur_node ;


        }else if(cur_node->type == EMPTY){
            free(cur_node);
        }
    
    }
    fclose(f);
    free(line);
    return 0;

}

struct node* search(char* rule, struct nodeQueue* q){
    for (int i =0;i< q->num ; i++){
        if (strcmp( q->queue[i]->content,rule)==0){
            return q->queue[i];
        }
    }

    return NULL;

}
int execute(char* line){

    pid_t pid;
    pid = fork();

    if (pid<0){
        return 2;
    }
    if (pid == 0) {
        char **liste = NULL;
        size_t i = 0;

        char *args[] = {"sh", "-c", line, NULL};
        execvp("sh", args);

        for (size_t k = 0; k < i; k++) free(liste[k]);
        free(liste);

        return 2;


    }else{

        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status)){
            int code = WEXITSTATUS(status);
            if (code != 0){
                printf("minimake: *** [%s] Error %d\n", line, code);
                return 2;

            }else{
                return 0;
            }
        }
        
    }
    return 2;
}

int execution_listing(struct node* elt, struct nodeQueue** nodeQueue,struct nodeQueue** varQueue){
    if (!elt){
        return 2;
    }
    //struct node* cur_node =NULL;
    struct nodeQueue* nq = *nodeQueue;
    int found;
    for(int i = 0; i < elt->num_children; i++){


        if (elt->children[i]->type == DEP){
            found = 0;
            for (int j = 0; j <nq->num;j++){
                if (!strcmp(elt->children[i]->content,nq->queue[j]->content)){
                    execution_listing(nq->queue[j],nodeQueue,varQueue);
                    found =1;
                }
            }

            if (!found){
                FILE* test_p = fopen(elt->children[i]->content,"r");
                if (test_p){ 
                    fclose(test_p);
                }else{
                    
                    printf("minimake: *** No rule to make target '%s', needed by '%s'.  Stop.\n",elt->children[i]->content, elt->content);
                    
                    return 2;
                }
            }
        }


        if (elt->children[i]->type == EXEC){
            printf("%s\n",elt->children[i]->content);
            fflush(stdout);
            execute(elt->children[i]->content);
        }
    }

    
    return 0;
    

}

void print_p( struct nodeQueue* varQueue,struct nodeQueue* nodeQueue){





    printf("# variables\n");


    for (int i = 0; i < varQueue->num; i++){
        struct node* var = varQueue-> queue[i];
        printf("'%s' = '%s'\n",
            var->content,
            var->num_children > 0 ? var->children[0]->content : "");
    }

    
    printf("\n# rules\n");




    for (int i=0; i <nodeQueue ->num;i++){
        struct node* rule =nodeQueue->queue[i];

        if (strchr(rule->content, '$') || strlen(rule -> content) ==0){
            continue;
        }

        printf("(%s):", rule->content);

        for (int j=0;j< rule-> num_children;j++){
            if (rule->children[j]->type == DEP){
                if (strlen(rule->children[j]->content) > 0){
                    printf(" [%s]", rule -> children[j]-> content);
                }
            }
        }
        printf( "\n");


        for (int j=0; j <rule->num_children; j++){
            if (rule-> children[j] -> type == EXEC){
                printf("\t'%s'\n", rule-> children[j] ->content);
            }
        }
    }
}


int main(int argc, char* argv[]){


    struct nodeQueue* n =NULL;
    struct nodeQueue* v =NULL;
    int done = 0;








    int fm=0;
    int h=0;
    //HEL¨P
    for (int i = 0; i<argc;i++){
        if (strcmp(argv[i],"-h")==0){
            h=i;
        }
        if (strcmp(argv[i],"-f")==0){
            fm =i;
        }
    }


    if (h!=0 && (!fm || (h!=fm+1 && fm!=argc-1))){

        printf("Usage: minimake [OPTIONS] [TARGETS]\n");
        printf("    OPTIONS can be:\n");
        printf("        \"-h\"            to display the helper\n");
        printf("        \"-p\"            to print the rules and variables\n");
        printf("        \"-f\" <filename> to change the make config file, \"Makefile\" by default\n");
        printf("    TARGETS are target name of makefile rule to execute\n");
        
        
        return 0;
    }


    if (!done){
        //PRETTY PRINT
        for (int i = 0; i<argc;i++){
            
            if (strcmp(argv[i],"-p")==0 && !done){

                
                for (int j = 0; j<argc;j++){

                    if (strcmp(argv[j],"-f")==0){
                        openAndParse(argv[j+1],&n,&v);
                        expand_print(&v);
                        for (int k = 0; k < n->num; k++) {
                            expand_node(n->queue[k], &v);
                        }
                        print_p(v,n);
                        done =1;
                    }
                }
                if (!done){
                    openAndParse("Makefile",&n,&v);
                    expand_print(&v);
                    for (int k = 0; k < n->num; k++) {
                        expand_node(n->queue[k], &v);
                    }
                    print_p(v,n);
                    done=1;
                }
            }
        }
    }



    
        

    //ELSE
    if (!done){

        int* num = calloc(argc-1,sizeof(int));
        int m=0;
        char* buffer = "Makefile";
        struct node* elt;
        int retour;
        for (int i = 1; i<argc;i++){
            
            if (strcmp(argv[i],"-f")==0 && !done){
                if (i+1>= argc){
                    printf("minimake: *** No file given.  Stop.\n");
                    free(num);
                    return 2;
                }
                buffer = argv[i+1];
                
                i++;
            }else{
                num[m]=i;
                m++;
            }

        }
        retour = openAndParse(buffer,&n,&v);

        if (retour == -1){
            printf("minimake: *** No file.  Stop.\n");
            free(num);
            destroy_queue(&n);
            destroy_queue(&v);
            return 3;
        }
        if (n->num ==0){
            printf("minimake: *** No targets.  Stop.\n");
            free(num);
            destroy_queue(&n);
            destroy_queue(&v);
            return 2;
        }
        expand(&v);


        for (int i=0;i<n->num;i++){
            expand_node(n->queue[i],&v);
        }
        int valid_rules = 0;
        for (int i = 0; i < n->num; i++){
            if (!strchr(n->queue[i]->content, '$') && strlen(n->queue[i]->content) > 0)
                valid_rules++;
        }

            if (valid_rules == 0){
                printf("minimake: *** No targets.  Stop.\n");
                free(num);
                destroy_queue(&n);
                destroy_queue(&v);
                return 2;
            }

        
        done =1;
        if (m==0){
            if (n->num >0){
                execution_listing(n->queue[0],&n,&v);
            }
            free(num);
        }else{
            for (int i = 0; i<m;i++){
                elt = search(argv[num[i]],n);
                if (elt){
                    execution_listing(elt,&n,&v);
                }else{
                    printf("minimake: *** No rule to make target '%s'.  Stop.\n",argv[num[i]]);
                    free(num);
                    destroy_queue(&n);
                    destroy_queue(&v);
                    return 2;
                }
            }
            free(num);
        }
    }

    destroy_queue(&n);
    destroy_queue(&v);
    return 0;
}