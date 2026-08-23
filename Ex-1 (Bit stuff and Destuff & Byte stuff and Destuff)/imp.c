#include"head.h"
int readFile(char* ipfile,struct Frame f[]){
    FILE* fp=fopen(ipfile,"r");
    if(fp==NULL){
      printf("file is empty");
      return -1;
    }
    int count=0;
    int ch;
    while((ch=fgetc(fp))!=EOF){
      if(ch!='\n' && ch!='\r'){
         count++;
      }
    }
    fseek(fp,0,SEEK_SET);
    int nframe=count/DATA_SZ;
    if(count%DATA_SZ!=0){
       nframe=nframe+1;
    }
    int i;
    size_t byteread;
    for(i=0;i<nframe;i++){
       strcpy(f[i].sflag,START_FLAG);
       strcpy(f[i].addr,ADDR);
       strcpy(f[i].control,CTRL);
       int k = 0;
       while (k < DATA_SZ && (ch = fgetc(fp)) != EOF){
          if (ch == '\n' || ch == '\r')
            continue;
          f[i].data[k] = (char)ch;
          k++;
       }
       while (k < DATA_SZ){
         f[i].data[k] = '0';
         k++;
       }
       f[i].data[DATA_SZ] = '\0';
       strcpy(f[i].fcs,FCS);
       strcpy(f[i].eflag,END_FLAG);
    }
    fclose(fp);
    FILE* fp2=fopen("frames.txt","w");
    for(i=0;i<nframe;i++){
       fprintf(fp2, "%s%s%s",
         f[i].sflag,
         f[i].addr,
         f[i].control);
       for (int j = 0; j < DATA_SZ; j++){
          if (f[i].data[j] == '0' || f[i].data[j] == '1'){
             fputc(f[i].data[j], fp2);
          }
       }
       fprintf(fp2, "%s%s\n",
        f[i].fcs,
        f[i].eflag);
    }
    fclose(fp2);
    return nframe;
}

void bitStuff(struct Frame f[], int nframe){
   int i;
   for(i=0;i<nframe;i++){
      char stuff[65];
      strcpy(stuff, f[i].data);
      int j,datalen=strlen(stuff);
      for(j=0;stuff[j]!='\0';j++){
         if(stuff[j] == '0'){
           if(stuff[j+1]=='1' && stuff[j+2]=='1' && stuff[j+3]=='1' && stuff[j+4]=='1' && stuff[j+5]=='1'){
             int k;
             for(k=datalen;k>j+5;k--){
                stuff[k+1]=stuff[k];
             }
             stuff[j+6] = '0';
             datalen=datalen+1;
             stuff[datalen]='\0';
           }
         }
      }
      strcpy(f[i].data, stuff);
   }
   FILE* fp4=fopen("bitstuff.txt","w");
   if(fp4==NULL){
      printf("file not opened");
      return;
    }
   for(i=0;i<nframe;i++){
      fprintf(fp4, "%s%s%s",
         f[i].sflag,
         f[i].addr,
         f[i].control);
      for (int j = 0; f[i].data[j]!='\0'; j++){
          if (f[i].data[j] == '0' || f[i].data[j] == '1'){
             fputc(f[i].data[j], fp4);
          }
       }
      fprintf(fp4, "%s%s\n",
        f[i].fcs,
        f[i].eflag);
      }
   fclose(fp4);
}

void bitDestuff(char *framefile)
{
    FILE *fp5 = fopen(framefile, "r");
    if (fp5 == NULL)
    {
        printf("File not exist\n");
        return;
    }
    char line[200];
    printf("BitDestuffing\n");
    while (fgets(line, sizeof(line), fp5) != NULL)
    {
        line[strcspn(line, "\n")] = '\0';
        int datastart = 24;
        int dataend = -1;
        int total_len = strlen(line);
        int len = total_len;
        for (int i = datastart; i + 7 < len; i++)
        {
            if (line[i] == '0' &&
                line[i + 1] == '1' &&
                line[i + 2] == '1' &&
                line[i + 3] == '1' &&
                line[i + 4] == '1' &&
                line[i + 5] == '1' &&
                line[i + 6] == '1' &&
                line[i + 7] == '0')
            {
                dataend = i - strlen(FCS);
                break;
            }
        }
        if (dataend == -1)
        {
            printf("End flag not found\n");
            continue;
        }
        char out[300];
        int l=0;
        for(int k=0;k<datastart;k++){
           out[l++]=line[k];
        }
        int flag=0;
        for(int i=datastart;i<dataend;i++){
           char bit=line[i];
           if(bit=='1'){
             out[l++]=bit;
             flag++;
           }
           else{
             if(flag==5){
               flag=0;
             }
             else{
               out[l++]=bit;
               flag=0;
             }
           }
        }
        for(int k=dataend;k<total_len;k++){
           out[l++]=line[k];
        }
        out[l]='\0';
        printf("%s\n",out);
    }
    fclose(fp5);
}

void byteStuff(struct Frame f[], int nframe){
   int i;
   for(i=0;i<nframe;i++){
      char stuff[200]="";
      char byte[9];
      int len=strlen(f[i].data);
      int j;
      for(j=0;j<len;j+=8){
         strncpy(byte,&f[i].data[j],8);
         byte[8]='\0';
         if(strcmp(byte,FLAG)==0||strcmp(byte,ESC)==0){
           strcat(stuff,ESC);
         }
         strcat(stuff,byte);
      }
      strcpy(f[i].data,stuff);
   }
   FILE* fp6=fopen("bytestuff.txt","w");
   if(fp6==NULL){
     printf("cannot open the file");
     return;
   }
   for(i=0;i<nframe;i++){
      fprintf(fp6,"%s%s%s",
           f[i].sflag,
           f[i].addr,
           f[i].control);
      fprintf(fp6,"%s",f[i].data);
      fprintf(fp6,"%s%s\n",
                f[i].fcs,
                f[i].eflag);
   }
   fclose(fp6);
}

void byteDestuff(char* framefile){
     FILE* fp7=fopen(framefile,"r");
     if(fp7==NULL){
       printf("cannot open the file");
       return;
     }
     char line[300];
     printf("ByteDestuffing\n");
     while(fgets(line,sizeof(line),fp7)!=NULL){
        line[strcspn(line,"\n")]='\0';
        int total_len=strlen(line);
        int datastart=24;
        int dataend=total_len-strlen(FCS)-strlen(END_FLAG);
        char destuff[300]="";
        strncat(destuff,line,datastart);
        int i=datastart;
        while(i<dataend){
           char byte[9];
           strncpy(byte,&line[i],8);
           byte[8]='\0';
           if(strcmp(byte,ESC)==0){
             i+=8;
             strncpy(byte,&line[i],8);
             byte[8]='\0';
           }
           strcat(destuff,byte);
           i+=8;
        }
        strcat(destuff,&line[dataend]);
        printf("%s\n",destuff);
     }
     fclose(fp7);
}