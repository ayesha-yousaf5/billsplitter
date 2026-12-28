// Window version of the bill splitter, using only the Windows API.
#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0600
#define _WIN32_IE 0x0600
#include<windows.h>
#include<commctrl.h>
#include<cmath>
#include<set>
#include<sstream>
#include<iomanip>
#include "bill.h"

enum{ ID_ALL=101, ID_ONE, ID_AMOUNT, ID_PAYER, ID_FRIEND, ID_OTHERS, ID_ADD, ID_CALC, ID_CLEAR, ID_LIST, ID_STATUS };

const COLORREF GREEN= RGB(15,118,110), GREEN_DARK= RGB(11,90,84), RED= RGB(185,28,28), GREY= RGB(90,100,110);
const int HEADER= 70;

Bill bill;
HWND win, friendLabel, othersLabel;
HFONT normalFont, titleFont, boldFont;
int dpi= 96;
bool statusIsError= false;

int px(int n){ return MulDiv(n, dpi, 96); }
HWND item(int id){ return GetDlgItem(win, id); }

// The window works with wide text; the Bill class works with UTF-8 strings.
string toUtf8(const wstring &w){
    int n= WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,NULL,0,NULL,NULL);
    string s(n,'\0');
    WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,&s[0],n,NULL,NULL);
    s.resize(n-1);
    return s;
}
wstring toWide(const string &s){
    int n= MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,NULL,0);
    wstring w(n,L'\0');
    MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,&w[0],n);
    w.resize(n-1);
    return w;
}
wstring trim(const wstring &w){
    size_t a= w.find_first_not_of(L" \t\r\n");
    if(a==wstring::npos) return L"";
    return w.substr(a, w.find_last_not_of(L" \t\r\n")-a+1);
}
wstring textOf(int id){
    int n= GetWindowTextLengthW(item(id));
    wstring w(n+1,L'\0');
    GetWindowTextW(item(id),&w[0],n+1);
    w.resize(n);
    return trim(w);
}
wstring money(double value){
    wostringstream out;
    out<<L"Rs "<<fixed<<setprecision(2)<<value;
    return out.str();
}

Bill::Type chosenType(){
    return SendMessageW(item(ID_ONE),BM_GETCHECK,0,0)==BST_CHECKED ? Bill::PAY_FOR_ONE : Bill::PAY_FOR_ALL;
}
void showStatus(const wstring &text, bool error){
    statusIsError= error;
    SetWindowTextW(item(ID_STATUS), text.c_str());
    InvalidateRect(item(ID_STATUS),NULL,TRUE);
}
// Adding is off by default and only offered when there is a matching bill to add to.
void refreshForm(){
    bool one= chosenType()==Bill::PAY_FOR_ONE;
    ShowWindow(friendLabel, one?SW_SHOW:SW_HIDE);
    ShowWindow(item(ID_FRIEND), one?SW_SHOW:SW_HIDE);
    SetWindowTextW(othersLabel, one?L"Other friends (one name per line, can be empty)":L"Friends being paid for (one name per line)");
    SendMessageW(item(ID_ADD),BM_SETCHECK,BST_UNCHECKED,0);
    EnableWindow(item(ID_ADD), bill.canAddTo(chosenType()));
}
void fail(const wstring &message, int id){
    showStatus(message,true);
    SetFocus(item(id));
}

void showResults(){
    HWND list= item(ID_LIST);
    ListView_DeleteAllItems(list);
    for(size_t i=0; i<bill.names.size(); i++){
        double balance= bill.balanceOf(bill.names[i]);
        wstring name= toWide(bill.names[i]);
        wstring what= balance>0 ? L"Needs to collect" : balance<0 ? L"Needs to pay" : L"Nothing to pay";
        wstring amount= money(fabs(balance));
        LVITEMW row= {};
        row.mask= LVIF_TEXT;
        row.iItem= (int)i;
        row.pszText= &name[0];
        SendMessageW(list,LVM_INSERTITEMW,0,(LPARAM)&row);
        row.iSubItem= 1; row.pszText= &what[0];
        SendMessageW(list,LVM_SETITEMTEXTW,i,(LPARAM)&row);
        row.iSubItem= 2; row.pszText= &amount[0];
        SendMessageW(list,LVM_SETITEMTEXTW,i,(LPARAM)&row);
    }
}

void calculateBill(){
    bool one= chosenType()==Bill::PAY_FOR_ONE;
    wstring amountText= textOf(ID_AMOUNT);
    wchar_t *end= NULL;
    double amount= wcstod(amountText.c_str(),&end);
    if(amountText.find_first_not_of(L"0123456789.")!=wstring::npos || amountText.empty() || *end || amount<=0)
        return fail(L"Enter the total bill as a number above 0, for example 300.",ID_AMOUNT);

    wstring payer= textOf(ID_PAYER), payee= textOf(ID_FRIEND);
    if(payer.empty()) return fail(L"Enter the name of the payer.",ID_PAYER);
    if(one && payee.empty()) return fail(L"Enter the friend the payer is covering.",ID_FRIEND);

    vector<string> others;
    set<wstring> seen;
    seen.insert(payer);
    if(one && !seen.insert(payee).second)
        return fail(L"The payer and the covered friend must be different people.",ID_FRIEND);
    wistringstream lines(textOf(ID_OTHERS));
    wstring line;
    while(getline(lines,line)){
        line= trim(line);
        if(line.empty()) continue;
        if(!seen.insert(line).second)
            return fail(L"\""+line+L"\" is entered twice. Use a different name for each person.",ID_OTHERS);
        others.push_back(toUtf8(line));
    }
    if(!one && others.empty()) return fail(L"Enter at least one friend.",ID_OTHERS);

    bool add= SendMessageW(item(ID_ADD),BM_GETCHECK,0,0)==BST_CHECKED;
    bill.startBill(chosenType(), add);
    if(one) bill.coverOneFriend(toUtf8(payer),toUtf8(payee),others,amount);
    else bill.calculate(toUtf8(payer),others,amount);

    showResults();
    wostringstream status;
    if(bill.billCount==1) status<<L"This bill only: "<<money(amount);
    else status<<L"Total of "<<bill.billCount<<L" bills added together";
    showStatus(status.str(),false);
    refreshForm();
}

void clearAll(){
    bill= Bill();
    int ids[]= {ID_AMOUNT,ID_PAYER,ID_FRIEND,ID_OTHERS};
    for(int id : ids) SetWindowTextW(item(id),L"");
    showResults();
    showStatus(L"Fill in the bill, then press Calculate.",false);
    refreshForm();
    SetFocus(item(ID_AMOUNT));
}

HWND make(const wchar_t *kind, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id=0, DWORD ex=0){
    HWND c= CreateWindowExW(ex,kind,text,WS_CHILD|WS_VISIBLE|style,px(x),px(y),px(w),px(h),win,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
    SendMessageW(c,WM_SETFONT,(WPARAM)normalFont,TRUE);
    return c;
}
HFONT makeFont(int size, int weight){
    return CreateFontW(-px(size),0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
}

void buildForm(){
    const DWORD EDIT= WS_TABSTOP|ES_AUTOHSCROLL;
    // Left side: the bill
    make(L"BUTTON",L"Payer pays the full bill for everyone",WS_GROUP|WS_TABSTOP|BS_AUTORADIOBUTTON,24,88,330,24,ID_ALL);
    make(L"BUTTON",L"Payer covers one friend, others pay a share",BS_AUTORADIOBUTTON,24,114,330,24,ID_ONE);
    make(L"STATIC",L"Total bill (Rs)",WS_GROUP,24,150,150,20);
    make(L"EDIT",L"",EDIT,24,172,150,28,ID_AMOUNT,WS_EX_CLIENTEDGE);
    make(L"STATIC",L"Payer",0,190,150,164,20);
    make(L"EDIT",L"",EDIT,190,172,164,28,ID_PAYER,WS_EX_CLIENTEDGE);
    othersLabel= make(L"STATIC",L"",0,24,212,330,20);
    make(L"EDIT",L"",WS_TABSTOP|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN,24,234,330,104,ID_OTHERS,WS_EX_CLIENTEDGE);
    friendLabel= make(L"STATIC",L"Friend the payer covers",0,24,350,330,20);
    make(L"EDIT",L"",EDIT,24,372,330,28,ID_FRIEND,WS_EX_CLIENTEDGE);
    make(L"BUTTON",L"Add to the previous bill",WS_TABSTOP|BS_AUTOCHECKBOX,24,412,330,24,ID_ADD);
    make(L"BUTTON",L"Calculate",WS_TABSTOP|BS_OWNERDRAW,24,446,214,38,ID_CALC);
    make(L"BUTTON",L"Clear",WS_TABSTOP,250,446,104,38,ID_CLEAR);

    // Right side: the result
    HWND heading= make(L"STATIC",L"Result",0,384,88,380,24);
    SendMessageW(heading,WM_SETFONT,(WPARAM)boldFont,TRUE);
    make(L"STATIC",L"",0,384,114,392,40,ID_STATUS);
    HWND list= make(WC_LISTVIEWW,L"Result",WS_TABSTOP|WS_BORDER|LVS_REPORT|LVS_SINGLESEL|LVS_NOSORTHEADER,384,160,392,324,ID_LIST);
    SendMessageW(list,LVM_SETEXTENDEDLISTVIEWSTYLE,0,LVS_EX_FULLROWSELECT);
    const wchar_t *titles[]= {L"Name",L"What to do",L"Amount"};
    int widths[]= {136,130,106};
    for(int i=0;i<3;i++){
        LVCOLUMNW col= {};
        col.mask= LVCF_TEXT|LVCF_WIDTH|LVCF_FMT;
        col.fmt= i==2 ? LVCFMT_RIGHT : LVCFMT_LEFT;
        col.cx= px(widths[i]);
        col.pszText= (LPWSTR)titles[i];
        SendMessageW(list,LVM_INSERTCOLUMNW,i,(LPARAM)&col);
    }
    // An empty image list makes the rows taller and easier to read.
    ListView_SetImageList(list,ImageList_Create(1,px(28),ILC_COLOR,1,1),LVSIL_SMALL);
    SendMessageW(item(ID_ALL),BM_SETCHECK,BST_CHECKED,0);
    clearAll();
}

void drawCalculateButton(DRAWITEMSTRUCT *d){
    HBRUSH brush= CreateSolidBrush((d->itemState&ODS_SELECTED)?GREEN_DARK:GREEN);
    FillRect(d->hDC,&d->rcItem,brush);
    DeleteObject(brush);
    SetBkMode(d->hDC,TRANSPARENT);
    SetTextColor(d->hDC,RGB(255,255,255));
    SelectObject(d->hDC,boldFont);
    DrawTextW(d->hDC,L"Calculate",-1,&d->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    if(d->itemState&ODS_FOCUS){
        RECT r= d->rcItem;
        InflateRect(&r,-px(4),-px(4));
        DrawFocusRect(d->hDC,&r);
    }
}

LRESULT CALLBACK onMessage(HWND h, UINT msg, WPARAM wp, LPARAM lp){
    switch(msg){
        case WM_CREATE:
            win= h;
            buildForm();
            return 0;
        case WM_COMMAND:
            switch(LOWORD(wp)){
                case ID_ALL: case ID_ONE: if(HIWORD(wp)==BN_CLICKED) refreshForm(); break;
                case ID_CALC: case IDOK: calculateBill(); break;
                case ID_CLEAR: clearAll(); break;
            }
            return 0;
        case DM_GETDEFID:   // Enter presses Calculate
            return MAKELRESULT(ID_CALC,DC_HASDEFID);
        case WM_DRAWITEM:
            drawCalculateButton((DRAWITEMSTRUCT*)lp);
            return TRUE;
        case WM_NOTIFY:{
            NMLVCUSTOMDRAW *d= (NMLVCUSTOMDRAW*)lp;
            if(d->nmcd.hdr.idFrom!=ID_LIST || d->nmcd.hdr.code!=(UINT)NM_CUSTOMDRAW) break;
            if(d->nmcd.dwDrawStage==CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if(d->nmcd.dwDrawStage==CDDS_ITEMPREPAINT && d->nmcd.dwItemSpec<bill.names.size()){
                double balance= bill.balanceOf(bill.names[d->nmcd.dwItemSpec]);
                d->clrText= balance<0 ? RED : balance>0 ? GREEN : GREY;
                return CDRF_NEWFONT;
            }
            return CDRF_DODEFAULT;
        }
        case WM_CTLCOLORSTATIC:
            SetBkMode((HDC)wp,TRANSPARENT);
            if((HWND)lp==item(ID_STATUS)) SetTextColor((HDC)wp,statusIsError?RED:GREY);
            return (LRESULT)GetStockObject(WHITE_BRUSH);
        case WM_PAINT:{
            PAINTSTRUCT ps;
            HDC dc= BeginPaint(h,&ps);
            RECT r;
            GetClientRect(h,&r);
            r.bottom= px(HEADER);
            HBRUSH brush= CreateSolidBrush(GREEN);
            FillRect(dc,&r,brush);
            DeleteObject(brush);
            SetBkMode(dc,TRANSPARENT);
            SetTextColor(dc,RGB(255,255,255));
            r.left= px(24);
            HGDIOBJ old= SelectObject(dc,titleFont);
            DrawTextW(dc,L"Bill Splitter",-1,&r,DT_VCENTER|DT_SINGLELINE);
            SelectObject(dc,old);
            EndPaint(h,&ps);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show){
    INITCOMMONCONTROLSEX icc= {sizeof(icc),ICC_LISTVIEW_CLASSES|ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);
    HDC screen= GetDC(NULL);
    dpi= GetDeviceCaps(screen,LOGPIXELSX);
    ReleaseDC(NULL,screen);
    normalFont= makeFont(15,FW_NORMAL);
    boldFont= makeFont(16,FW_SEMIBOLD);
    titleFont= makeFont(26,FW_SEMIBOLD);

    WNDCLASSW wc= {};
    wc.lpfnWndProc= onMessage;
    wc.hInstance= inst;
    wc.hCursor= LoadCursorW(NULL,(LPCWSTR)IDC_ARROW);
    wc.hIcon= LoadIconW(NULL,(LPCWSTR)IDI_APPLICATION);
    wc.hbrBackground= (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName= L"BillSplitterWindow";
    RegisterClassW(&wc);

    DWORD style= WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    RECT r= {0,0,px(800),px(508)};
    AdjustWindowRect(&r,style,FALSE);
    HWND h= CreateWindowExW(0,wc.lpszClassName,L"Bill Splitter",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,inst,NULL);
    ShowWindow(h,show);

    MSG msg;
    while(GetMessageW(&msg,NULL,0,0)>0){
        if(!IsDialogMessageW(h,&msg)){
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return 0;
}
