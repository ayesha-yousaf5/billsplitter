#include<iostream>
#include<string>
#include<vector>
#include "bill.h"
using namespace std;

void display(const Bill &b){
    cout<<" Everyone needs to pay the amount as following:"<<endl;
    for(const string &name : b.names){
        double balance= b.balanceOf(name);
        if(balance>0){
            cout<<name<<" =  need to collect rupees: "<<balance<<endl;
        }
        else if(balance<0){
            cout<<name<<"  =  need to pay rupees: "<<-balance<<endl;
        }
        else{
            cout<<name<<" = no balance"<<endl;
        }
    }
}

// Bills are separate unless the user answers y.
bool askToAdd(const Bill &b, Bill::Type type){
    if(!b.canAddTo(type)) return false;
    char answer;
    cout<<"Add this to the previous bill? (y/n)"<<endl;
    cin>>answer;
    return answer=='y' || answer=='Y';
}

int main(){
    Bill b1;
    string payer;
    string payee;
    double amount;
    string friends;
    vector<string> payees;
    vector<string> others;
    int n;
    int choose;
    do{
        cout<<"choose the scenario:"<<endl;
        cout<<"1.if the payer has to pay full amount of all friends."<<endl;
        cout<<"2. if the payer has to pay the amount of one friend from all friends."<<endl;
        cout<<"3. Exit"<<endl;
        cin>>choose;
        cin.ignore();
        switch(choose){
            case 1:
                cout<<"In this case all friends are payee and one is payer."<<endl;
                cout<<"Enter the number of all friends including payer: "<<endl;
                cin>>n;
                cin.ignore();
                cout<<"Enter the Total Amount"<<endl;
        cin>>amount;
                cout<<"Enter name of payer : "<<endl;
                cin>>payer;
                cin.ignore();
                payees.clear();
                for(int i =0 ; i<n-1 ; i++){
                    cout<<"Enter name of other friends: (payee)"<<endl;
                    cin>>friends;
                    cin.ignore();
                    payees.push_back(friends);
                }
                b1.startBill(Bill::PAY_FOR_ALL, askToAdd(b1, Bill::PAY_FOR_ALL));
                b1.calculate(payer, payees, amount);
                
                display(b1);
                break;
            case 2:
                cout<<"In this case payer will pay the amount of one friend(payee)"<<endl;
                cout<<"Enter the number of all friends including payer and payee: "<<endl;
                cin>>n;
                cin.ignore();
                cout<<"Enter the Total Amount"<<endl;
        cin>>amount;
                cout<<"Enter name of payer : "<<endl;
                cin>>payer;
                cin.ignore();
                cout<<"Enter name of payee : "<<endl;
                cin>>payee;
                cin.ignore();
                others.clear();
                for(int i =0 ; i<n-2 ; i++){
                    cout<<"Enter name of other friends : "<<endl;
                    cin>>friends;
                    cin.ignore();
                    others.push_back(friends);
                }
                b1.startBill(Bill::PAY_FOR_ONE, askToAdd(b1, Bill::PAY_FOR_ONE));
                b1.coverOneFriend(payer, payee, others, amount);
                display(b1);
                break;
            case 3:
                cout<<" Exit "<<endl;
                break;
            default:
                cout << "Invalid entry,\n  Please Enter the number between 1-3 " << endl;
                break;
        }
    }
    while(choose!=3);
    return 0;
}
