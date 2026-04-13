#include <iostream>
#include <vector>
#include <string>

using namespace std;

class player;

// base class
class game_object {
protected:
    char symbol;

public:
    game_object(char s) : symbol(s) {}
    virtual ~game_object() {}

    char get_symbol() { return symbol; }

    virtual bool is_passable() { return true; }
    virtual bool effect(player& p) = 0;
    virtual string inspect() { return "Object"; }
    virtual game_object* clone() = 0;
};

// player class
class player : public game_object {
private:
    int hp = 100;
    int str = 15;
    int def = 5;
    vector<int> keys;

public:
    int r, c;

    player() : game_object('@') {}

    int get_hp(){ return hp; }
    int get_str(){ return str; }
    int get_def(){ return def; }

    void add_hp(int v){ hp += v; }
    void add_str(int v){ str += v; }
    void add_def(int v){ def += v; }

    void add_key(int t){ keys.push_back(t); }

    bool has_key(int t){
        for(int k: keys) if(k==t) return true;
        return false;
    }

    void use_key(int t){
        for(int i=0;i<keys.size();i++){
            if(keys[i]==t){ keys.erase(keys.begin()+i); return; }
        }
    }

    void print_stats(){
        cout << "HP: " << hp << " STR: " << str << " DEF: " << def << " Keys: ";
        if(keys.empty()) cout << "none";
        else for(int k: keys) cout << k << " ";
        cout << endl;
    }

    bool effect(player& p){ return false; }

    game_object* clone(){ return new player(); }
};

// tiles class
class empty_tile : public game_object {
public:
    empty_tile() : game_object('.') {}
    bool effect(player& p){ return false; }
    string inspect(){ return "Empty"; }
    game_object* clone(){ return new empty_tile(); }
};

class wall : public game_object {
public:
    wall() : game_object('#') {}
    bool is_passable(){ return false; }
    bool effect(player& p){ cout << "Wall blocks you.\n"; return false; }
    string inspect(){ return "Wall"; }
    game_object* clone(){ return new wall(); }
};

class goal : public game_object {
public:
    goal() : game_object('X') {}
    bool effect(player& p){
        cout << "You reached the goal!\n";
        p.add_hp(-9999);
        return false;
    }
    string inspect(){ return "Goal"; }
    game_object* clone(){ return new goal(); }
};

class enemy : public game_object {
private:
    int hp, str, def;
public:
    enemy(int h=30,int s=8,int d=3):game_object('E'){hp=h;str=s;def=d;}

    bool effect(player& p){
        cout<<"Enemy!\n";
        while(p.get_hp()>0 && hp>0){
            int dmg = p.get_str()-def;
            if(dmg<0)dmg=0;
            hp-=dmg;
            cout<<"You deal "<<dmg<<endl;

            if(hp<=0){ cout<<"Enemy defeated!\n"; return true; }

            dmg = str-p.get_def();
            if(dmg<0)dmg=0;
            p.add_hp(-dmg);
            cout<<"Enemy deals "<<dmg<<endl;
        }
        return false;
    }

    string inspect(){ return "Enemy"; }
    game_object* clone(){ return new enemy(hp,str,def); }
};

// key and door class
class key_item : public game_object {
    int type;
public:
    key_item(int t=1):game_object('K'){type=t;}
    bool effect(player& p){ cout<<"Got key "<<type<<endl; p.add_key(type); return true; }
    string inspect(){ return "Key type "+to_string(type); }
    game_object* clone(){ return new key_item(type); }
};

class door : public game_object {
    int type;
public:
    door(int t=1):game_object('D'){type=t;}

    bool is_passable(){ return false; }

    bool effect(player& p){
        if(p.has_key(type)){
            cout<<"Unlocked door "<<type<<endl;
            p.use_key(type);
            return true;
        }
        cout<<"Need key "<<type<<endl;
        return false;
    }

    string inspect(){ return "Door type "+to_string(type); }
    game_object* clone(){ return new door(type); }
};

// floors class
class damaging_floor : public game_object {
protected:
    int dmg;
public:
    damaging_floor(char s,int d):game_object(s){dmg=d;}
    bool effect(player& p){
        cout<<"Damage "<<dmg<<endl;
        p.add_hp(-dmg);
        return false;
    }
};

class poison_floor : public damaging_floor {
public:
    poison_floor():damaging_floor('P',5){}
    game_object* clone(){ return new poison_floor(); }
};

class lava_floor : public damaging_floor {
public:
    lava_floor():damaging_floor('V',15){}
    game_object* clone(){ return new lava_floor(); }
};

// dungeon class
class dungeon {
public:
    int rows, cols;
    string name;
    vector<vector<game_object*>> grid;

    dungeon(int r,int c,string n){
        rows=r; cols=c; name=n;
        grid.resize(r, vector<game_object*>(c));
        for(int i=0;i<r;i++)
            for(int j=0;j<c;j++)
                grid[i][j]=new empty_tile();
    }

    ~dungeon(){
        for(auto& row:grid)
            for(auto o:row)
                delete o;
    }

    void set(int r,int c,game_object* o){
        delete grid[r][c];
        grid[r][c]=o;
    }

    void print(int pr,int pc){
        cout<<"\n  ";
        for(int j=0;j<cols;j++) cout<<j+1<<" ";
        cout<<endl;

        for(int i=0;i<rows;i++){
            cout<<i+1<<" ";
            for(int j=0;j<cols;j++){
                if(i==pr&&j==pc) cout<<"@ ";
                else cout<<grid[i][j]->get_symbol()<<" ";
            }
            cout<<endl;
        }
    }
};

// where we play
void play(dungeon& d){
    player p;

    for(int i=0;i<d.rows;i++)
        for(int j=0;j<d.cols;j++)
            if(d.grid[i][j]->get_symbol()=='@'){
                p.r=i; p.c=j;
                d.set(i,j,new empty_tile());
            }

    while(p.get_hp()>0){
        d.print(p.r,p.c);
        p.print_stats();

        cout<<"Move (WASD / Inspect / Quit): ";
        string m; cin>>m;
        for(char& c:m)c=tolower(c);

        if(m=="quit") break;

        if(m=="inspect"){
            int r,c;
            cout<<"Row: ";cin>>r;
            cout<<"Col: ";cin>>c;
            cout<<d.grid[r-1][c-1]->inspect()<<endl;
            continue;
        }

        int nr=p.r,nc=p.c;
        if(m=="w")nr--;
        else if(m=="s")nr++;
        else if(m=="a")nc--;
        else if(m=="d")nc++;

        if(nr<0||nr>=d.rows||nc<0||nc>=d.cols) continue;

        game_object* obj=d.grid[nr][nc];

        if(!obj->is_passable()){
            if(!obj->effect(p)) continue;
            d.set(nr,nc,new empty_tile());
        } else {
            bool rem=obj->effect(p);
            if(rem) d.set(nr,nc,new empty_tile());
        }

        p.r=nr; p.c=nc;
    }

    cout<<"Game Over\n";
}

// dungeon editor
void editor(vector<dungeon*>& ds){
    int r,c;
    cout<<"Rows: ";cin>>r;
    cout<<"Cols: ";cin>>c;

    string name;
    cout<<"Name: ";cin>>name;

    dungeon* d=new dungeon(r,c,name);

    while(true){
        d->print(-1,-1);
        cout<<"Place (#,@,X,E,K,D,P,V,.) or Q: ";
        string s; cin>>s;
        for(char& c:s)c=tolower(c);

        if(s=="q") break;

        int row,col;
        cout<<"Row: ";cin>>row;
        cout<<"Col: ";cin>>col;
        row--; col--;

        game_object* obj=nullptr;

        if(s=="#") obj=new wall();
        else if(s=="@") obj=new player();
        else if(s=="x") obj=new goal();
        else if(s=="e") obj=new enemy();
        else if(s=="k") obj=new key_item(1);
        else if(s=="d") obj=new door(1);
        else if(s=="p") obj=new poison_floor();
        else if(s=="v") obj=new lava_floor();
        else obj=new empty_tile();

        d->set(row,col,obj);
    }

    ds.push_back(d);
}

// preset dungeons
dungeon* d1(){
    dungeon* d=new dungeon(5,5,"Tutorial");
    d->set(0,0,new player());
    d->set(0,4,new goal());
    d->set(2,2,new enemy());
    return d;
}

dungeon* d2(){
    dungeon* d=new dungeon(5,6,"Castle");
    d->set(0,0,new player());
    d->set(0,5,new goal());
    d->set(3,3,new lava_floor());
    return d;
}

// main
int main(){
    cout<<"Welcome to Magic Tower\n";

    vector<dungeon*> ds;
    ds.push_back(d1());
    ds.push_back(d2());

    while(true){
        cout<<"\n1) Play\n2) Editor\n3) Exit\nChoice: ";
        int c; cin>>c;

        if(c==1){
            for(int i=0;i<ds.size();i++)
                cout<<i+1<<") "<<ds[i]->name<<endl;

            int x; cin>>x;
            play(*ds[x-1]);
        }
        else if(c==2){
            editor(ds);
        }
        else break;
    }

    for(auto d:ds) delete d;
}
