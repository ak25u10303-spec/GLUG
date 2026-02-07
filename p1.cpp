#include <iostream>

using namespace std;
int winner(int a[][3],int rows) {
    for(int i=0;i<rows;i++) {
        int count1=0,count2=0;
        for(int j=0;j<3;j++) {
            if(a[i][j]==1) {
                count1++;
            }
            else if(a[i][j]==0) {
                count2++;
            }
        }
        if(count1==3) {
            // cout<<"Player X won"<<endl;
            return 1;
        }
        else if(count2==3) {
            // cout<<"Player O won"<<endl;
            return 0;
        }
    }
    for(int i=0;i<rows;i++) {
        int count1=0,count2=0;
        for(int j=0;j<3;j++) {
            if(a[j][i]==1) {
                count1++;
            }
            else if(a[j][i]==0) {
                count2++;
            }
        }
        if(count1==3) {
            // cout<<"Player X won"<<endl;
            return 1;
        }
        else if(count2==3) {
            // cout<<"Player O won"<<endl;
            return 0;
        }
    }
    int count1=0,count2=0;
    for(int i=0;i<rows;i++) {
        if(a[i][i]==1) {
            count1++;
        }
        else if(a[i][i]==0) {
            count2++;
        }
        if(count1==3) {
            // cout<<"Player X won"<<endl;
            return 1;
        }
        else if(count2==3) {
            // cout<<"Player O won"<<endl;
            return 0;
        }
    }
    count1=0,count2=0;
    for(int i=0;i<3;i++) {
        if(a[i][2-i]==1) {
            count1++;
        }
        else if(a[i][2-i]==0) {
            count2++;
        }
        if(count1==3) {
            // cout<<"Player X won"<<endl;
            return 1;
        }
        else if(count2==3) {
            // cout<<"Player O won"<<endl;
            return 0;
        }
    }
    return 2;
}
int main() {
    int rows=3;
    int a[3][3];
    for(int i=0;i<3;i++) {
        for(int j=0;j<3;j++) {
            a[i][j] = (-1);
        }
    }
    char ch;
    int start,moves=0;
    cout<<"If you want to start with X, enter x and if u want to start with O then enter o: ";
    cin>>ch;
    if(ch=='X' || ch=='x') {
    cout<<"Starting will be with Player X"<<endl;
    start=1;
    }
    else {
    cout<<"Starting will be with Player O"<<endl;
    start=0;
    }
    while(winner(a,rows)==2 && moves!=9) {
        int p,q;
        int checker=0;
        if(start) {
            while(!checker) {
            cout<<"Player X, give your row number and column number: ";
            cin>>p>>q;
            if((p>=0 && p<3) && (q>=0 && q<3)) {
              if(a[p][q]==-1) {
                checker++;
              }
            else {
                cout<<"Overwriting, Enter again: "<<endl;
            }
        }
            else {
                cout<<"Please enter valid row number and column number"<<endl;
            }
        }
        }
        else {
            while(!checker) {
            cout<<"Player O, give your row number and column number: ";
            cin>>p>>q;
            if((p>=0 && p<3) && (q>=0 && q<3)) {
              if(a[p][q]==-1) {
                checker++;
              }
            else {
                cout<<"Overwriting, Enter again: "<<endl;
            }
        }
            else {
                cout<<"Please enter valid row number and column number"<<endl;
            }
        }
        }
        if(start) {
            a[p][q]=1;
            start=1-start;
        }
        else {
            a[p][q]=0;
            start=1-start;
        }
        moves++;
    }
    if(winner(a,rows)==1) cout<<"Player X won!!!!!!!"<<endl;
    else if(!winner(a,rows)) cout<<"Player O won!!!!!!!"<<endl;
    else cout<<"Tie"<<endl;
    return 0;
}