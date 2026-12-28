// The bill calculations, shared by the console program and the window program.
#ifndef BILL_H
#define BILL_H
#include<string>
#include<unordered_map>
#include<vector>
using namespace std;

class Bill{
    public:
    enum Type{ NONE, PAY_FOR_ALL, PAY_FOR_ONE };

    unordered_map<string, double> payment;
    vector<string> names;   // the order in which names were entered
    Type type= NONE;
    int billCount= 0;       // how many bills are in the current balances

    // The two types count balances differently, so only the same type can be added.
    bool canAddTo(Type newType) const{
        return billCount>0 && type==newType;
    }

    // Every bill starts from zero unless the user asks to add it to the previous one.
    void startBill(Type newType, bool addToPrevious){
        if(!addToPrevious || !canAddTo(newType)){
            payment.clear();
            names.clear();
            billCount= 0;
        }
        type= newType;
        billCount++;
    }

    // One payer covers the whole bill, split equally between all payees.
    void calculate(const string &payer, const vector<string> &payees, double amount){
        change(payer, -amount);
        for(const string &payee : payees){
            change(payee, amount/payees.size());
        }
    }

    // Everyone pays an equal share, but the payer also pays the payee's share.
    void coverOneFriend(const string &payer, const string &payee, const vector<string> &others, double amount){
        double splitAmount= amount/(others.size()+2);
        change(payer, -2*splitAmount);
        change(payee, 0);
        for(const string &other : others){
            change(other, -splitAmount);
        }
    }

    // Balance of one person. Tiny leftovers from division count as zero.
    double balanceOf(const string &name) const{
        auto found= payment.find(name);
        if(found==payment.end()) return 0;
        double balance= found->second;
        return (balance>-0.005 && balance<0.005) ? 0 : balance;
    }

    private:
    void change(const string &name, double amount){
        if(payment.find(name)==payment.end()) names.push_back(name);
        payment[name]+=amount;
    }
};
#endif
