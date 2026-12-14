#pragma once
#include "api.hpp"

namespace crps {

struct Totals {
    double sum=0;
    int count=0;

    double distance(double x,const Totals& left) const {
        return sum-2.*left.sum+(2.*left.count-count)*x;
    }
    void add(double x) {
        sum+=x;
        ++count;
    }
};

struct Tail {
    Totals full;
    std::vector<Totals> tree;
    Tail()=default;
    explicit Tail(int length):tree(length+1) {}

    double distance(double x,int rank) const {
        if(!full.count)return 0.;
        Totals left;
        for(int p=rank;p;p-=p&-p){
            left.sum+=tree[p].sum;
            left.count+=tree[p].count;
        }
        return full.distance(x,left);
    }
    void insert(double x,int rank) {
        full.add(x);
        for(int p=rank+1;p<int(tree.size());p+=p&-p)tree[p].add(x);
    }
};

struct Target {
    struct Base { double a,b; };
    int h=0,first=0,stop=0,prefix=0;
    bool volatility=false;
    std::vector<double> y,dist;
    std::vector<int> order,rank;
    std::vector<Base> reference;

    double distance(const Tail& tail,int i) const {
        return dist[i]+tail.distance(y[i],rank[i]);
    }
    void prepare(const double* x,int start,int finish,int horizon,bool vol) {
        first=start;stop=finish;h=horizon;volatility=vol;
        prefix=first-h+1;
        y.resize(stop);
        dist.resize(stop);
        rank.resize(stop);
        order.resize(stop);
        reference.resize(stop-first);
        for(int i=0;i<stop;++i){
            double value=0.;
            for(int j=1;j<=h;++j)value+=vol?x[i+j]*x[i+j]:x[i+j];
            y[i]=vol?std::sqrt(value):value;
            order[i]=i;
        }
        std::vector<uint64_t> keys(stop);
        for(int i=0;i<stop;++i){
            const auto v=std::bit_cast<uint64_t>(y[i]);
            keys[i]=v>>63?~v:v^(uint64_t{1}<<63);
        }
        for(int shift=0;shift<64;shift+=11){
            int offsets[2048]{};
            for(auto key:keys)++offsets[(key>>shift)&2047];
            int begin=0;
            for(int& pos:offsets){
                const int width=pos;
                pos=begin;
                begin+=width;
            }
            for(int i:order)rank[offsets[(keys[i]>>shift)&2047]++]=i;
            order.swap(rank);
        }
        Totals prefix_totals,left;
        for(int i=0;i<prefix;++i)prefix_totals.add(y[i]);
        int after=0;
        double pairs=0.;
        for(int i:order){
            const double value=y[i];
            rank[i]=after;
            dist[i]=prefix_totals.distance(value,left);
            if(i<prefix){
                pairs+=left.count*value-left.sum;
                left.add(value);
            }else ++after;
        }
        Tail tail(after);
        for(int t=first;t<stop;++t){
            if(t>first){
                const int i=t-h;
                pairs+=distance(tail,i);
                tail.insert(y[i],rank[i]);
            }
            const double m=t-h+1;
            reference[t-first]={distance(tail,t)/m,pairs/(m*m)};
        }
    }
};

struct Cache {
    std::vector<double> series;
    std::array<Target,6> slots;
    size_t cursor=0;
    const Target& get(const double* x,int n,int first,int stop,int h,bool vol) {
        if(series.size()!=size_t(n) || std::memcmp(x,series.data(),size_t(n)*sizeof(double))!=0){
            series.assign(x,x+n);
            for(auto& slot:slots)slot.h=0;
            cursor=0;
        }
        for(const auto& item:slots)if(item.h==h && item.volatility==vol &&
                                    item.first==first && item.stop==stop)return item;
        Target& result=slots[cursor];
        cursor=(cursor+1)%slots.size();
        result.prepare(x,first,stop,h,vol);
        return result;
    }
};

struct Episode {
    struct Point { double value; Totals left; };
    std::vector<int> positions;
    std::vector<Point> sorted;
    std::vector<int> lookup;
    Totals prefix;
    Tail tail;
    int updated=0;
    double pairs=0.,cross=0.;

    int count() const {return prefix.count+tail.full.count;}
    void prepare(int mature){
        updated=mature;
        sorted.reserve(positions.size());
        const int past=int(std::lower_bound(positions.begin(),positions.end(),mature)-positions.begin());
        tail=Tail(int(positions.size())-past);
    }
    void append(const Target& target,int i){
        const double x=target.y[i];
        sorted.push_back({x,prefix});
        if(i<target.prefix){
            pairs+=prefix.count*x-prefix.sum;
            prefix.add(x);
            cross+=target.dist[i];
        }
    }
    int find(double x) const {
        return int(std::lower_bound(sorted.begin(),sorted.end(),x,
            [](const Point& p,double v){return p.value<v;})-sorted.begin());
    }
    double distance(double x,int index) const {
        const auto& left=index==int(sorted.size())?prefix:sorted[index].left;
        return prefix.distance(x,left)+tail.distance(x,index-left.count);
    }
    void insert(const Target& target,int i,int rank,const Tail& all){
        pairs+=distance(target.y[i],rank);
        cross+=target.distance(all,i);
        tail.insert(target.y[i],rank-sorted[rank].left.count);
    }
    void advance(const Target& target,const std::vector<int>& local,
                 const Tail& all,int through,int start) {
        if(through-updated>count()){
            cross=0.;
            for(int j=0;j<count();++j)cross+=target.distance(all,positions[j]);
        } else if(count()){
            for(int j=updated;j<through;++j){
                const double x=target.y[j];
                const int rank=lookup.empty()?find(x):lookup[j-target.prefix];
                cross+=distance(x,rank);
            }
        }
        updated=through;
        const int cutoff=std::min(start,through);
        while(count()<int(positions.size()) && positions[count()]<cutoff){
            const int i=positions[count()];
            insert(target,i,local[i],all);
        }
    }
};

inline void evaluate(const double* x,const int32_t* states,int n,int from,int until,
                     int h,bool volatility,double prior,bool current,double* errors) {
    const int stop=until-h;
    if(stop-h<100)return;
    const int first=std::max(from,h+99);
    static thread_local Cache cache;
    const Target& source=cache.get(x,n,first,stop,h,volatility);
    const int prefix=source.prefix;
    std::unordered_map<int,int> index;
    index.reserve(16);
    if(std::all_of(states+1,states+stop,[&](int32_t label){return label==states[0];})){
        for(int t=first;t<stop;++t){
            const auto [a,b]=source.reference[t-first];
            const size_t j=2*size_t(t-from);
            errors[j]=errors[j+1]=std::max(0.,a-b);
        }
        return;
    }
    std::vector<int> owner(stop,-1),local(stop);
    constexpr int quick=256;
    int direct[quick];
    std::fill_n(direct,quick,-1);
    int size=0;
    for(int t=first;t<stop;++t)if(states[t]>=0){
        int& idx=states[t]<quick?direct[states[t]]:index.try_emplace(states[t],-1).first->second;
        if(idx<0)idx=size++;
        owner[t]=idx;
    }
    std::vector<Episode> groups(size);
    for(int i=0;i<stop;++i){
        if(i<first && states[i]>=0){
            if(states[i]<quick)owner[i]=direct[states[i]];
            else if(auto pos=index.find(states[i]);pos!=index.end())owner[i]=pos->second;
        }
        if(owner[i]>=0)groups[owner[i]].positions.push_back(i);
    }

    int start=first;
    while(start>0 && states[start-1]==states[first])--start;
    const int initial=(!current && start<prefix)?owner[first]:-1;
    Episode frozen;
    if(initial>=0){
        const auto& rows=groups[initial].positions;
        frozen.sorted.reserve(std::lower_bound(rows.begin(),rows.end(),start)-rows.begin());
        frozen.lookup.resize(stop-prefix);
    }
    std::vector<Episode*> dense;
    for(auto& g:groups){
        g.prepare(prefix);
        if(g.positions.size()>=size_t(stop/5)){
            g.lookup.resize(stop-prefix);
            dense.push_back(&g);
        }
    }
    for(int i:source.order){
        if(i>=prefix){
            for(auto* g:dense)g->lookup[i-prefix]=int(g->sorted.size());
            if(initial>=0)frozen.lookup[i-prefix]=int(frozen.sorted.size());
        }
        if(owner[i]<0)continue;
        Episode& g=groups[owner[i]];
        local[i]=int(g.sorted.size());
        g.append(source,i);
        if(owner[i]==initial && i<start)frozen.append(source,i);
    }

    Tail all(stop-prefix);
    for(int t=first;t<stop;++t){
        if(t>first){
            if(states[t]!=states[t-1])start=t;
            const int j=t-h;
            all.insert(source.y[j],source.rank[j]);
            if(initial>=0 && start<first)
                frozen.cross+=frozen.distance(source.y[j],frozen.lookup[j-prefix]);
        }
        auto [a,b]=source.reference[t-first];
        double loss=a-b;
        if(owner[t]>=0){
            const bool ongoing=initial>=0 && start<first;
            Episode& g=ongoing?frozen:groups[owner[t]];
            if(!ongoing)g.advance(source,local,all,t-h+1,current?t:start);
            if(g.count()){
                const double den=prior+g.count(),m=t-h+1;
                const int rank=ongoing?frozen.lookup[t-prefix]:local[t];
                loss=(prior*a+g.distance(source.y[t],rank))/den-
                    (prior*prior*b+g.pairs+prior*g.cross/m)/(den*den);
            }
        }
        const size_t j=2*size_t(t-from);
        errors[j]=std::max(0.,loss);
        errors[j+1]=std::max(0.,a-b);
    }
}
}
extern "C" int score(const double* x,const int32_t* z,int n,int begin,int end,int h,
                     int vol,double prior,int current,double* errors) {
    if(h<1||n<=h||begin<0||end<=h||begin>=end-h||end>n||prior<=0)return -1;
    crps::evaluate(x,z,n,begin,end,h,vol,prior,current,errors);
    return 0;
}
