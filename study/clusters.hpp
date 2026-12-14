#pragma once
#include "api.hpp"

namespace regime_clusters {
using std::array;
using std::min;
using std::max;
using std::sqrt;
using std::exp;
using std::log;
constexpr int D=4, M=16, H=8, K=4;
using Vec=array<double,D>;
using Curve=array<double,H>;
using Rng=std::mt19937_64;
inline double sq(double x){return x*x;}
inline double random01(Rng &r){return (r()>>11)*0x1.0p-53;}
template<size_t N> inline double norm2(const array<double,N>& x,const array<double,N>& y) {
    double s=0;
    for(size_t j=0;j<N;++j)s+=sq(x[j]-y[j]);
    return s;
}
template<size_t N> inline void move_to(array<double,N>& x,const array<double,N>& y,double eta) {
    for(size_t j=0;j<N;++j)x[j]+=eta*(y[j]-x[j]);
}

struct Window {
    array<double,32> raw{},scaled{};
    int size=0;
    double mean=0,scatter=0,origin=0,scale=1;
    Vec summary{};
    Curve shape{};

    bool next(const Input& a,int t,int width) {
        const double val=a(t);
        raw[t%width]=val;
        if(t<64){
            const double d=val-origin;
            origin+=d/(t+1);
            scatter+=d*(val-origin);
            scale=sqrt(max(1.e-24,scatter/(t+1)));
        }
        if(t+1<width)return false;
        size=width;
        double s=0;
        shape.fill(0.);
        for(int j=0;j<width;++j) {
            double z=std::clamp((raw[(t+1+j)%width]-origin)/scale,-12.,12.);
            scaled[j]=z;
            shape[j*H/width]+=z*(double(H)/width);
            s+=z;
        }
        if(std::all_of(scaled.begin()+1,scaled.begin()+width,[&](double z){return z==scaled[0];})){
            mean=scaled[0];
            summary={std::asinh(mean),log(.12),0.,0.};
            return true;
        }
        mean=s/width;
        double tail=0,energy=0,lag=0,prev=0;
        for(int j=0;j<width;++j){
            const double d=scaled[j]-mean;
            tail=max(tail,std::abs(d));
            energy+=d*d;
            lag+=prev*d;
            prev=d;
        }
        const double sd=sqrt(energy/width);
        const double ac=lag/(energy+1.e-8);
        summary={std::asinh(mean),log(.12+sd),.65*ac,.25*tail/(sd+.12)};
        return true;
    }
};

inline Curve panel(const Input& a,const Window& w,int t){
    Curve curve=w.shape;
    for(int p=1;p<min(3,a.d);++p){
        auto value=[&](int i){return a(t-w.size+1+i,p);};
        const auto [mean,scatter]=centered_moments(w.size,value);
        const double factor=(double(H)/w.size)/sqrt(max(1.e-16,scatter/w.size));
        for(int i=0;i<w.size;++i)curve[i*H/w.size]+=factor*(value(i)-mean);
    }
    for(double& z:curve)z/=min(a.d,3);
    return curve;
}

struct Ball {
    Vec x{},scatter{};
    double n=0,when=0,timevar=0;
    int last=0;
    void add(const Vec& y,int t,double w=1.) {
        const double p=w/(n+w);
        for(int i=0;i<D;++i){
            const double diff=y[i]-x[i];
            scatter[i]+=n*p*diff*diff;
            x[i]+=p*diff;
        }
        timevar+=n*p*sq(t-when);
        when+=p*(t-when);
        n+=w;
        last=t;
    }
    void merge(const Ball& b){
        if(!b.n)return;
        if(!n){*this=b;return;}
        const double p=b.n/(n+b.n);
        for(int i=0;i<D;++i)scatter[i]+=b.scatter[i]+p*n*sq(b.x[i]-x[i]);
        move_to(x,b.x,p);
        timevar+=b.timevar+p*n*sq(b.when-when);
        when+=p*(b.when-when);
        last=max(last,b.last);
        n+=b.n;
    }
    void fade(double factor){
        n*=factor;
        for(double& v:scatter)v*=factor;
        timevar*=factor;
    }
    double variance()const{
        return std::accumulate(scatter.begin(),scatter.end(),0.)/max(n,1.e-12);
    }
    double added_radius2(double d)const{
        return (variance()+d/(n+1))*n/(n+1);
    }
};

struct Groups {
    int leader[M]{};
    Groups(){std::iota(leader,leader+M,0);}
    int find(int i){while(i!=leader[i])i=leader[i]=leader[leader[i]];return i;}
    void link(int i,int j){leader[find(j)]=find(i);}
};

struct Pool {
    Ball b[M]{};
    int label[M]{},next=0;
    Pool(){std::fill_n(label,M,-1);}
    int fresh(int i,const Vec& x,int t){
        b[i]=Ball{};
        b[i].add(x,t);
        return label[i]=next++;
    }
    int weakest()const{
        int u=0;
        for(int i=1;i<M;++i){
            if(!b[i].n)return i;
            if(b[i].n<b[u].n || (b[i].n==b[u].n && b[i].last<b[u].last))u=i;
        }
        return u;
    }
    int nearest(const Vec& x,double& d,int except=-1)const{
        d=1.e90;
        int k=-1;
        for(int i=0;i<M;++i)if(b[i].n && i!=except){
            const double z=norm2(b[i].x,x);
            if(z<d){d=z;k=i;}
        }
        return k;
    }
    int pair_merge(){
        int u=0,v=1;
        double best=1.e90;
        for(int i=0;i<M;++i){
            if(!b[i].n)return i;
            for(int j=0;j<i;++j){
                double d=norm2(b[i].x,b[j].x);
                if(d<best){best=d;u=i;v=j;}
            }
        }
        if(b[u].n>b[v].n)std::swap(u,v);
        b[v].merge(b[u]);
        b[u]=Ball{};
        return u;
    }
    void remap(Groups& g) {
        int ids[M]{},nk=0;
        unsigned oldmask[M]{},newmask[M]{};
        for(int i=0;i<M;++i)if(b[i].n){
            int pos=int(std::find(ids,ids+nk,label[i])-ids);
            if(pos==nk)ids[nk++]=label[i];
            oldmask[pos]|=1u<<i;
            newmask[g.find(i)]|=1u<<i;
        }
        int mapped[M]{};
        std::fill_n(mapped,M,-1);
        for(;;){
            double best=.249999;
            int k=-1,h=-1;
            for(int i=0;i<M;++i)if(newmask[i]&&mapped[i]<0){
                for(int j=0;j<nk;++j)if(newmask[i]&oldmask[j]){
                    const double sim=double(std::popcount(newmask[i]&oldmask[j]))/
                                     std::popcount(newmask[i]|oldmask[j]);
                    if(sim>best || (sim==best && h>=0 && ids[j]<ids[h])){best=sim;k=i;h=j;}
                }
            }
            if(k<0)break;
            mapped[k]=ids[h];
            oldmask[h]=0;
        }
        for(int i=0;i<M;++i)if(b[i].n){
            int& id=mapped[g.find(i)];
            if(id<0)id=next++;
            label[i]=id;
        }
    }
};

struct Centers {
    Vec x[K]{};
    double weight[K]{};
    int count=0;
    int closest(const Vec& y, double& cost)const{
        cost=1.e90;
        int k=0;
        for(int i=0;i<count;++i){
            const double d=norm2(x[i],y);
            if(d<cost){k=i;cost=d;}
        }
        return k;
    }
    int update(const Vec& y,double gate=.65) {
        double d;
        int k=closest(y,d);
        if(count<K && d>gate*gate){
            k=count++;
            x[k]=y;
            weight[k]=1;
        }else move_to(x[k],y,1./min(90.,++weight[k]));
        return k;
    }
    double refit(const Ball* b,int length,int target,int iterations=2){
        while(count<target){
            int j=-1;
            double far=1.e-12;
            for(int i=0;i<length;++i)if(b[i].n){
                double d;
                closest(b[i].x,d);
                if(d*b[i].n>far){far=d*b[i].n;j=i;}
            }
            if(j<0)break;
            x[count++]=b[j].x;
        }
        double sse=0;
        for(int it=0;it<=iterations;++it){
            Vec sums[K]{};
            std::fill_n(weight,K,0.);
            sse=0;
            for(int i=0;i<length;++i)if(b[i].n){
                double d;
                const int k=closest(b[i].x,d);
                sse+=b[i].n*d;
                weight[k]+=b[i].n;
                for(int j=0;j<D;++j)sums[k][j]+=b[i].n*b[i].x[j];
            }
            if(it<iterations)for(int k=0;k<count;++k)if(weight[k]>0)
                for(int j=0;j<D;++j)x[k][j]=sums[k][j]/weight[k];
        }
        return sse;
    }
};

struct Buckets {
    Ball bins[16]{};
    int n=0;
    Ball summary()const{
        Ball result;
        for(int i=0;i<n;++i)result.merge(bins[i]);
        return result;
    }
    void expire(Ball& cell,int cutoff){
        if(!n || bins[0].last>cutoff)return;
        int j=1;
        while(j<n && bins[j].last<=cutoff)++j;
        std::move(bins+j,bins+n,bins);
        n-=j;
        cell=summary();
    }
    Ball push(const Vec& y,int t){
        bins[n]=Ball{};
        bins[n++].add(y,t);
        for(int j=n-1;j>=2 && bins[j-2].n==bins[j].n;j-=2){
            bins[j-2].merge(bins[j-1]);
            std::move(bins+j,bins+n,bins+j-1);
            --n;
        }
        return summary();
    }
};

struct SummaryTree : Pool {
    Centers macro;
    int parent[M]{};
    Ball nodes[4]{};
    Buckets bins[M];
    double budget=.26;
    Ball snapshot[6][M]{};
    int block=0;
    void rebalance(){
        Centers local;
        local.refit(b,M,4);
        std::fill_n(nodes,4,Ball{});
        for(int i=0;i<M;++i)if(b[i].n){
            double d;
            parent[i]=local.closest(b[i].x,d);
            nodes[parent[i]].merge(b[i]);
        }
    }
    void compress(){
        budget*=2;
        for(int i=0;i<M;++i)if(b[i].n){
            for(int j=0;j<i;++j)if(b[j].n){
                const double loss=norm2(b[i].x,b[j].x)*b[i].n*b[j].n/(b[i].n+b[j].n);
                if(loss<=budget){
                    b[j].merge(b[i]);
                    b[i]=Ball{};
                    break;
                }
            }
        }
    }
    int step(int id,const Vec& v,int t){
        int winner=-1,node=0;
        double d=1.e90;
        if(id==126)for(int i=0;i<M;++i)bins[i].expire(b[i],t-192);
        if(id==111 || id==114){
            for(int j=0;j<4;++j)if(nodes[j].n && norm2(v,nodes[j].x)<d){
                d=norm2(v,nodes[j].x);node=j;
            }
            if(id==114 && t%16==0){
                for(Ball& cell:b)cell.fade(.92);
                for(Ball& nd:nodes)nd.fade(.92);
            }
            d=1.e90;
            for(int i=0;i<M;++i)if(b[i].n && parent[i]==node){
                double x=norm2(v,b[i].x);
                if(x<d){winner=i;d=x;}
            }
        }else winner=nearest(v,d);
        bool accept=false;
        if(winner>=0){
            const Ball& c=b[winner];
            if(id==111)accept=c.added_radius2(d)<.068;
            if(id==112)accept=d*c.n/(c.n+1)<=budget && d<=sq(.32*std::exp2(1+int(std::log2(1+c.n)/3)));
            if(id==113)accept=d<max(.09,3.8*c.variance());
            if(id==114)accept=d<max(.105,2.4*c.variance());
            if(id==126)accept=d<max(.14,3*c.variance());
        }
        if(!accept){
            int k=weakest();
            if(b[k].n && id==112){
                do{compress();k=weakest();}while(b[k].n);
            }
            if(b[k].n && id==113){
                double oldest=double(t)-128;
                int stale=-1;
                for(int i=0;i<M;++i){
                    double at=b[i].when-1.28*sqrt(b[i].timevar/b[i].n);
                    if(at<oldest){stale=i;oldest=at;}
                }
                k=stale>=0?stale:pair_merge();
            }else if(b[k].n && id!=126)k=pair_merge();
            winner=k;
            fresh(k,v,t);
            if(id==126){bins[k]=Buckets{};bins[k].push(v,t);}
            if(id==111 || id==114)rebalance();
        }else if(id==126)b[winner]=bins[winner].push(v,t);
        else{
            b[winner].add(v,t);
            if(id==111||id==114)nodes[parent[winner]].add(v,t);
        }
        if(!macro.count || !(t%8) || (!accept && macro.count<K)){
            if(id==113){
                const int level=min(5,std::countr_zero(unsigned(++block)));
                std::copy_n(b,M,snapshot[level]);
                Ball mixed[7*M];
                std::copy_n(b,M,mixed);
                for(int j=0;j<6;++j)for(int k=0;k<M;++k){
                    Ball& h=mixed[M*(j+1)+k];
                    h=snapshot[j][k];
                    h.fade(.16/(1+j));
                }
                macro.refit(mixed,7*M,K);
            }else macro.refit(b,M,K);
        }
        double loss;
        return macro.closest(v,loss);
    }
};

struct Coreset {
    using Bucket=array<Ball,M>;
    Bucket tree[30]{},pending{};
    int n=0;
    unsigned levels=0;
    Centers macro;
    static Bucket reduce(const Bucket& a,const Bucket& b,Rng& rng){
        Ball points[2*M];
        std::copy(a.begin(),a.end(),points);
        std::copy(b.begin(),b.end(),points+M);
        double loss[2*M];
        std::fill_n(loss,2*M,1.);
        int assignment[2*M]{};
        for(int k=0;k<M;++k){
            double total=0;
            for(int i=0;i<2*M;++i)total+=loss[i]*points[i].n;
            if(total<=1.e-15)break;
            double u=random01(rng)*total;
            int center=-1;
            for(int i=0;i<2*M;++i){
                const double mass=loss[i]*points[i].n;
                if(mass<=0)continue;
                center=i;
                if(u<mass)break;
                u-=mass;
            }
            if(center<0)break;
            for(int i=0;i<2*M;++i){
                const double d=norm2(points[center].x,points[i].x);
                if(k==0 || d<loss[i]){loss[i]=d;assignment[i]=k;}
            }
        }
        Bucket out{};
        for(int i=0;i<2*M;++i)out[assignment[i]].merge(points[i]);
        return out;
    }
    int step(const Vec& v,int t,Rng& r){
        pending[n++].add(v,t);
        if(n==M){
            unsigned level=0;
            while(level<29 && ((1u<<level)&levels)){
                pending=reduce(tree[level],pending,r);
                levels^=1u<<level++;
            }
            tree[level]=pending;
            levels|=1u<<level;
            for(unsigned l=0;l<level;++l)if(levels&(1u<<l))pending=reduce(tree[l],pending,r);
            for(unsigned l=level+1;l<std::bit_width(levels);++l)if(levels&(1u<<l))pending=reduce(tree[l],pending,r);
            macro.refit(pending.data(),M,K);
            n=0;
            pending={};
        }
        if(!levels)return macro.update(v);
        double d;
        return macro.closest(v,d);
    }
};

struct Density: Pool {
    double shared[M][M]{},rad[M]{},hist[M][D][7]{};
    Vec velocity[M]{},grid[M]{};
    int overlap[M][M]{},archive_at[M]{},archive_label[M]{},restored_at=-1;
    Ball archive[M]{};
    double dist[M][M]{},local[M]{};
    void reset(int i){
        rad[i]=.32;
        local[i]=0.;
        grid[i]={};
        velocity[i]={};
        for(auto& h:hist[i])std::fill_n(h,7,0.);
        for(int j=0;j<M;++j){shared[i][j]=shared[j][i]=0;overlap[i][j]=overlap[j][i]=0;}
    }
    void remember(int i,int t){
        const int h=int(std::min_element(archive_at,archive_at+M)-archive_at);
        archive[h]=b[i];
        archive_label[h]=label[i];
        archive_at[h]=t;
    }
    int insert(int id,const Vec& v,int t,int slot=-1){
        const int j=slot<0?weakest():slot;
        reset(j);
        if(id==129){
            for(int h=0;h<M;++h)if(archive[h].n && norm2(v,archive[h].x)<.09){
                const Ball previous=archive[h];
                const int key=archive_label[h];
                archive[h]=Ball{};
                archive_at[h]=0;
                if(b[j].n)remember(j,t);
                b[j]=previous;
                b[j].add(v,t);
                label[j]=key;
                restored_at=t;
                return j;
            }
            if(b[j].n)remember(j,t);
        }
        fresh(j,v,t);
        return j;
    }
    void decay(int id,int t){
        if(t%8)return;
        for(int i=0;i<M;++i)if(b[i].n){
            if(id==119){
                if(t-b[i].last>=180)b[i]=Ball{};
                continue;
            }
            if(id==128||id==137)continue;
            b[i].fade(id==118?.82:.94);
            if(id==117)for(double& p:shared[i])p*=.94;
            if(id==122)for(auto& h:hist[i])for(double& u:h)u*=.94;
            if(b[i].n<.25 || (id==116 && b[i].n<2 && t-b[i].last>64)){
                if(id==129)remember(i,t);
                b[i]=Ball{};
            }
        }
    }
    double projected(int i,const Vec& v)const{
        double score=0,ws=0;
        for(int j=0;j<D;++j){
            double w=b[i].n>3 && b[i].scatter[j]/b[i].n<.025?8:1;
            score+=w*sq(b[i].x[j]-v[j]);ws+=w;
        }
        return score*D/ws;
    }
    void mst(int id,Groups& g){
        double cost[M];
        int from[M]{};
        unsigned remaining=0;
        for(int i=0;i<M;++i){
            cost[i]=1.e80;
            if(b[i].n>=2.)remaining|=1u<<i;
        }
        if(!remaining)return;
        cost[std::countr_zero(remaining)]=0.;
        struct Edge {double d;int i,j;};
        Edge edges[M];
        int n=0;
        while(remaining){
            int i=std::countr_zero(remaining);
            for(unsigned bits=remaining;bits;bits&=bits-1){
                const int k=std::countr_zero(bits);
                if(cost[k]<cost[i])i=k;
            }
            if(cost[i]>0)edges[n++]={cost[i],i,from[i]};
            else if(from[i]!=i && dist[i][from[i]]==0. && b[from[i]].n>=2.)g.link(i,from[i]);
            remaining^=1u<<i;
            for(unsigned bits=remaining;bits;bits&=bits-1){
                const int k=std::countr_zero(bits);
                const double d=id==134?max(dist[i][k],max(local[i],local[k])):dist[i][k];
                if(d<cost[k]){cost[k]=d;from[k]=i;}
            }
        }
        if(id==125){
            for(int k=0;k<n;++k)if(edges[k].d<=.54)g.link(edges[k].i,edges[k].j);
            return;
        }
        std::sort(edges,edges+n,[](const Edge& a,const Edge& b){return a.d<b.d;});
        const double ceiling=n?edges[n-1].d+1.:1.;
        double best=-1,cut=0;
        for(int k=0;k<n;++k){
            double next_d=k+1<n?edges[k+1].d:ceiling;
            const double val=(k+1)*(1./max(.02,edges[k].d)-1./next_d);
            if(val>best && edges[k].d<=1.){best=val;cut=edges[k].d;}
        }
        for(int k=0;k<n;++k)if(edges[k].d<=cut)g.link(edges[k].i,edges[k].j);
    }
    void connect(int id){
        Groups g;
        unsigned nbr[M]{};
        for(int i=0;i<M;++i)if(b[i].n){
            double near[3]={10.,10.,10.};
            for(int j=0;j<M;++j)if(i!=j && b[j].n){
                double d=dist[i][j]=sqrt(norm2(b[i].x,b[j].x));
                for(double& h:near)if(d<h)std::swap(h,d);
            }
            local[i]=min(near[1],1.);
            if(id==132)for(int j=0;j<M;++j)if(b[j].n && j!=i && dist[i][j]<=near[2])nbr[i]|=1u<<j;
        }
        if(id==125 || id==134)mst(id,g);
        else if(id==121){
            for(int i=0;i<M;++i)if(b[i].n>=1.8){
                double h=.63;
                int parent=i;
                for(int j=0;j<M;++j)if(b[j].n>b[i].n && dist[i][j]<h){h=dist[i][j];parent=j;}
                g.link(i,parent);
            }
        }else for(int i=0;i<M;++i)if(b[i].n)for(int j=0;j<i;++j)if(b[j].n){
            const double d=dist[i][j];
            bool join=false;
            switch(id){
            case 116:join=min(b[i].n,b[j].n)>3 && d<.54;break;
            case 117:join=shared[i][j]>.25*min(b[i].n,b[j].n) && shared[i][j]>1.;break;
            case 118:join=min(b[i].n,b[j].n)>1.5 && norm2(grid[i],grid[j])==1.;break;
            case 119:join=min(b[i].n,b[j].n)>2 && d<.52;break;
            case 120:join=min(b[i].n,b[j].n)>=3 && d<rad[i]+rad[j];break;
            case 123:join=d<min(rad[i],rad[j])*.87;break;
            case 124:join=d<.52 && norm2(velocity[i],velocity[j])<.035;break;
            case 127:join=d<max(rad[i],rad[j]) && min(b[i].n,b[j].n)>2;break;
            case 129:join=min(b[i].n,b[j].n)>2 && d<.5;break;
            case 131:join=min(b[i].n,b[j].n)>2 && d<.5*(rad[i]+rad[j]);break;
            case 132:join=(nbr[i]&(1u<<j)) && (nbr[j]&(1u<<i)) && std::popcount(nbr[i]&nbr[j])>=2;break;
            case 135:join=min(b[i].n,b[j].n)>2 && max(projected(i,b[j].x),projected(j,b[i].x))<.32;break;
            default:break;
            }
            if(join)g.link(i,j);
        }
        remap(g);
    }

    int histogram(int i,const Vec& x,int t){
        if(i<0 || norm2(x,b[i].x)>.9)i=insert(122,x,t);
        else b[i].add(x,t);
        for(int j=0;j<D;++j)hist[i][j][std::clamp(int(3.5+3*x[j]),0,6)]++;
        if(!(t%8) && b[i].n>=12){
            for(int j=0;j<D;++j){
                auto* h=hist[i][j];
                int trough=-1;
                for(int p=1;p<6;++p)
                    if(h[p]<.35*min(h[p-1],h[p+1]) && min(h[p-1],h[p+1])>2.){trough=p;break;}
                if(trough<0)continue;
                int u=weakest();
                if(u==i || b[u].n>2)break;
                Vec high=b[i].x;
                high[j]=(trough-2.)/3.;
                insert(122,high,t,u);
                double portion=std::accumulate(h+trough+1,h+7,0.)/max(1.,std::accumulate(h,h+7,0.));
                b[u]=b[i];
                b[u].x=high;
                b[u].fade(portion);
                b[i].fade(1.-portion);
                b[i].x[j]=(trough-4.)/3.;
                for(int p=trough+1;p<7;++p)hist[u][j][p]=std::exchange(h[p],0.);
                for(int q=0;q<D;++q)if(q!=j)for(int p=0;p<7;++p){
                    hist[u][q][p]=hist[i][q][p]*portion;
                    hist[i][q][p]-=hist[u][q][p];
                }
                if(norm2(x,b[u].x)<norm2(x,b[i].x))i=u;
                break;
            }
        }
        for(int j=0;j<M;++j)if(i!=j && b[j].n && norm2(b[i].x,b[j].x)<.035){
            b[i].merge(b[j]);
            for(int p=0;p<D;++p)for(int k=0;k<7;++k)hist[i][p][k]+=hist[j][p][k];
            b[j]=Ball{};
        }
        return label[i];
    }
    int cloud(const Vec& x,int t){
        int winner=-1;unsigned active=0;
        double best=-1.;
        for(int i=0;i<M;++i)if(b[i].n){
            const double d=norm2(x,b[i].x),n=b[i].n+1.;
            const double e=1./n+sq((n-1.)/n)*d/(n*max(1.e-10,b[i].added_radius2(d)));
            if((n==2 && d<.45) || (n>2 && e<(1.+sq(2.5))/n)){
                b[i].add(x,t);
                active|=1u<<i;
                const double typical=1.-e*.5;
                if(typical>best){best=typical;winner=i;}
            }
        }
        if(winner<0)winner=insert(128,x,t);
        for(unsigned bits=active;bits;bits&=bits-1){
            int j=std::countr_zero(bits);
            if(j==winner)continue;
            int n=++overlap[winner][j];overlap[j][winner]=n;
            if(n>.5*min(b[winner].n,b[j].n)){
                b[winner].merge(b[j]);
                b[winner].fade(1.-n/b[winner].n);
                b[j]=Ball{};
            }
        }
        return label[winner];
    }
    int step(int id,const Vec& v,int t){
        decay(id,t);
        double d=0;
        int i=nearest(v,d);
        if(id==122)return histogram(i,v,t);
        if(id==128)return cloud(v,t);
        if(id==137){
            double lowest=1.e80;
            int j=-1,covered=-1;
            for(int h=0;h<M;++h)if(b[h].n){
                const double distance=norm2(v,b[h].x);
                if(distance<=sq(rad[h]) && (covered<0 || distance<d)){covered=h;d=distance;}
                const double z=sqrt(distance)+rad[h];
                if(z<lowest){lowest=z;j=h;}
            }
            if(covered>=0){
                ++b[covered].n;
                b[covered].last=t;
                return label[covered];
            }
            if(j<0 || lowest>1.16){
                j=insert(id,v,t);
                rad[j]=0.;
            }else{
                rad[j]=lowest/2.;
                move_to(b[j].x,v,1.-rad[j]/sqrt(norm2(v,b[j].x)));
                b[j].n++;
                b[j].last=t;
            }
            return label[j];
        }
        if(id==135 && i>=0){
            d=1.e90;
            for(int j=0;j<M;++j)if(b[j].n){
                const double dist2=projected(j,v);
                if(dist2<d){i=j;d=dist2;}
            }
        }
        if(i<0){
            i=insert(id,v,t);
            if(id==118 || id==120)for(int j=0;j<D;++j)grid[i][j]=std::floor(v[j]*2.);
        }
        else if(id==117){
            unsigned hit=0;
            for(int j=0;j<M;++j)if(b[j].n){
                double q=norm2(v,b[j].x);
                if(q>.25)continue;
                for(unsigned bits=hit;bits;bits&=bits-1){
                    int k=std::countr_zero(bits);
                    shared[j][k]++;shared[k][j]++;
                }
                hit|=1u<<j;
                b[j].n++;b[j].last=t;
                move_to(b[j].x,v,.065*exp(-q*10.));
            }
            if(!hit)i=insert(id,v,t);
        }else if(id==118 || (id==120 && (b[i].n<3 || d>sq(rad[i])))){
            Vec cell;
            for(int j=0;j<D;++j)cell[j]=std::floor(v[j]*2.);
            i=-1;
            for(int j=0;j<M;++j)if(b[j].n && cell==grid[j]){i=j;break;}
            if(i<0){i=insert(id,v,t);grid[i]=cell;}
            else b[i].add(v,t);
        }else if(id==119){
            if(d>.12)i=insert(id,v,t);
            else{
                b[i].n++;b[i].last=t;
                if(d>.03)move_to(b[i].x,v,1./b[i].n);
            }
        }else if(id==123){
            double ds[M];int n=0;
            for(int j=0;j<M;++j)if(i!=j && b[j].n)ds[n++]=norm2(b[i].x,b[j].x);
            if(n>=3){std::nth_element(ds,ds+2,ds+n);rad[i]=std::clamp(sqrt(ds[2]),.2,.75);}
            if(d>sq(rad[i]))i=insert(id,v,t);
            else{
                b[i].add(v,t);
                for(int j=0;j<M;++j)if(i!=j && b[j].n){
                    const double q=norm2(b[i].x,b[j].x);
                    if(q<sq(rad[i]))move_to(b[j].x,b[i].x,.1*exp(-q/sq(rad[i])));
                    if(q<.015){b[i].merge(b[j]);b[j]=Ball{};}
                }
            }
        }else if(id==124){
            if(d>.18)i=insert(id,v,t);
            else b[i].add(v,t);
            Vec force{};int n=0;
            for(int j=0;j<M;++j)if(j!=i && b[j].n){
                const double q=norm2(b[j].x,b[i].x);
                if(q>.6)continue;
                ++n;
                for(int p=0;p<D;++p)force[p]+=.35*velocity[j][p]+(q<.05?-.16:.06)*(b[j].x[p]-b[i].x[p]);
            }
            if(n)for(int p=0;p<D;++p){
                velocity[i][p]=.5*velocity[i][p]+force[p]/n;
                b[i].x[p]+=velocity[i][p];
            }
        }else{
            bool accept=d<.11;
            if(id==116)accept=b[i].added_radius2(d)<.055 && d<.32;
            if(id==120)accept=true;
            if(id==121)accept=d<.14;
            if(id==125)accept=d<.08;
            if(id==127){
                rad[i]=std::clamp(.65*local[i]+.65*sqrt(b[i].variance()),.22,.75);
                accept=d<sq(rad[i]);
            }
            if(id==129)accept=d<max(.09,3.*b[i].variance());
            if(id==131)accept=d<sq(rad[i]);
            if(id==132)accept=d<.09;
            if(id==134)accept=d<.105;
            if(id==135)accept=d<.145;
            if(accept)b[i].add(v,t);
            else i=insert(id,v,t);
        }
        if(id==120)rad[i]=std::clamp(2.*sqrt(b[i].variance()),.2,.6);
        if(id==131)rad[i]=min(.85,sqrt(13.2767*max(.01,b[i].variance()/D)));
        if(t%8==0)connect(id);
        const double threshold=(id==116 || id==120)?3.:1.8;
        if(b[i].n<threshold && restored_at!=t){
            double best=1.e90;
            for(int j=0;j<M;++j)if(b[j].n>=threshold){
                double q=norm2(v,b[j].x);
                if(q<best){best=q;i=j;}
            }
        }
        return label[i];
    }
};

struct Evolution : Pool {
    Centers parent[5]{};
    double score[5]{};
    double avg=0,ph=0,low=0;
    int seen=0;
    static double fitness(Centers& c,const Ball* data,bool variable) {
        const double sse=c.refit(data,M,c.count,1);
        if(!variable)return sse;
        double silhouette=0,weight=0;
        for(int i=0;i<M;++i)if(data[i].n){
            double a=1.e80,b=1.e80;
            for(int j=0;j<c.count;++j){
                const double d=norm2(data[i].x,c.x[j])+data[i].variance();
                if(d<a){b=a;a=d;}
                else b=min(d,b);
            }
            silhouette+=data[i].n*(1.-sqrt(a/max(1.e-12,b)));
            weight+=data[i].n;
        }
        return c.count<2?2.:-silhouette/max(1.,weight)+.035*c.count;
    }
    void evolve(Rng& rng,bool variable) {
        for(int i=0;i<5;++i){
            if(!parent[i].count)parent[i].refit(b,M,variable?2+int(rng()%3):K);
            else if(!variable && parent[i].count<K)parent[i].refit(b,M,K,1);
            score[i]=fitness(parent[i],b,variable);
        }
        const int rounds=variable?15:2;
        for(int it=0;it<rounds;++it){
            int best=int(std::min_element(score,score+5)-score);
            int worst=int(std::max_element(score,score+5)-score);
            Centers child=parent[best];
            const Centers& other=parent[rng()%5];
            const int pos=int(rng()%child.count);
            if(variable && child.count>2 && (rng()&1))child.x[pos]=child.x[--child.count];
            else if(variable && child.count<K)child.refit(b,M,child.count+1,1);
            else child.x[pos]=other.x[rng()%other.count];
            int i=int(rng()%M);
            if(b[i].n)move_to(child.x[rng()%child.count],b[i].x,.2+.65*random01(rng));
            const double cost=fitness(child,b,variable);
            if(cost<score[worst]){parent[worst]=child;score[worst]=cost;}
        }
        const int best=int(std::min_element(score,score+5)-score);
        std::swap(parent[0],parent[best]);
        Groups groups;
        int first[K];
        std::fill_n(first,K,-1);
        for(int i=0;i<M;++i)if(b[i].n){
            double d;
            const int k=parent[0].closest(b[i].x,d);
            if(first[k]<0)first[k]=i;
            else groups.link(first[k],i);
        }
        remap(groups);
    }
    int step(int id,const Vec& v,int t,Rng& rng){
        double d;
        ++seen;
        if(t%16==0)for(Ball& cell:b)cell.fade(.92);
        int hit=nearest(v,d);
        if(d>.20){
            hit=weakest();
            fresh(hit,v,t);
        }else b[hit].add(v,t);
        if(!parent[0].count || (id==133 && t%8==0) || seen==16)evolve(rng,id==130);
        const int k=parent[0].closest(v,d);
        if(id==130){
            const double loss=sqrt(d);
            avg+=(loss-avg)/min(128,seen);
            ph+=loss-avg-.03;
            low=min(ph,low);
            if(ph-low>4.5){
                evolve(rng,true);
                ph=low=avg=0.;
                seen=1;
            }else move_to(parent[0].x[k],v,.035);
        }
        double cost;
        const int target=parent[0].closest(v,cost);
        int closest=-1;
        for(int j=0;j<M;++j)if(b[j].n){
            double z;
            if(parent[0].closest(b[j].x,z)!=target)continue;
            if(closest<0 || b[j].n>b[closest].n || (j==hit && b[j].n==b[closest].n))closest=j;
        }
        return label[closest<0?hit:closest];
    }
};

struct Frame : Pool {
    Vec pending[8]{};
    int used=0;
    int step(const Vec& x,int t){
        pending[used++]=x;
        if(used==8){
            Groups g;
            int counts[8]{};
            for(int i=0;i<8;++i)for(int j=0;j<i;++j)
                if(norm2(pending[i],pending[j])<.17){++counts[i];++counts[j];g.link(i,j);}
            Ball groups[8]{};
            for(int i=0;i<8;++i)if(counts[i])groups[g.find(i)].add(pending[i],t);
            for(const auto& block:groups)if(block.n){
                double d;
                int k=nearest(block.x,d);
                if(d<.38)b[k].merge(block);
                else{k=weakest();fresh(k,block.x,t);b[k]=block;}
            }
            for(Ball& v:b)v.fade(.96);
            used=0;
        }
        double d;
        const int k=nearest(x,d);
        return k<0?-1:label[k];
    }
};

struct Partition {
    Ball modes[M]{};
    double q[M+1]{1.};
    int count=0,identity[M]{},next_identity=0;
    int step(int id,const Vec& v,int t){
        const double sigma2=.115,alpha=.85;
        if(id==139){
            int winner=-1;
            double best=1.1;
            for(int i=0;i<count;++i){
                Ball& a=modes[i];
                const int lag=t/8-a.last/8;
                const double cost=lag<=0?norm2(a.x,v):.024*lag+norm2(a.x,v)/(1.+1./a.n+.12*lag);
                if(cost<best){best=cost;winner=i;}
            }
            if(winner<0){
                if(count<M)winner=count++;
                else{
                    winner=int(std::min_element(modes,modes+M,[](const Ball& a,const Ball& b){return a.last<b.last;})-modes);
                    modes[winner]=Ball{};
                }
                identity[winner]=next_identity++;
            }
            Ball& w=modes[winner];
            const int lag=t/8-w.last/8;
            if(w.n && lag>0)w.n=1./(1./w.n+.12*lag);
            w.add(v,t);
            return identity[winner];
        }
        const int k=min(count+1,M);
        double p[M]{},exponent[M]{},peak=-std::numeric_limits<double>::infinity(),total=0.;
        int winner=0;
        for(int i=0;i<k;++i){
            Ball& b=modes[i];
            if(id==138)b.fade(.985);
            const double s=sigma2*(1.+1./(.15+b.n));
            p[i]=(b.n+alpha*(id==138?double(i==count):q[i]))/(s*s);
            exponent[i]=-.5*norm2(v,b.x)/s;
            if(p[i]>0.)peak=max(peak,exponent[i]);
        }
        for(int i=0;i<k;++i)if(p[i]>0.){
            p[i]*=exp(exponent[i]-peak);
            total+=p[i];
            if(p[i]>p[winner])winner=i;
        }
        if(count<M && (id==138?winner==count:p[count]>1.e-8*total))++count;
        const double cutoff=total*(id==138?1.e-7:1.e-12);
        total=0.;
        for(int i=0;i<count;++i){
            if(p[i]<=cutoff)p[i]=0.;
            total+=p[i];
        }
        if(id==138){
            for(int i=0;i<count;++i)if(p[i]>0.)modes[i].add(v,t,p[i]/total);
        }else{
            double cumulative=0.,next[M+1]{};
            for(int i=0;i<count;++i){
                const double r=p[i]/total;
                next[i+1]=q[i]*max(0.,1.-cumulative);
                cumulative+=r;
                if(r>0.)modes[i].add(v,t,r);
                next[i+1]+=q[i+1]*cumulative;
            }
            const double z=std::accumulate(next,next+count+1,0.);
            if(z>1.e-16)for(int i=0;i<=count;++i)q[i]=next[i]/z;
        }
        return winner;
    }
};

struct Resonance : Pool {
    Vec lo[M]{},hi[M]{};
    bool links[M][M]{};
    int act(const Vec& v,int t,int id,double vigilance){
        Vec z;
        for(int p=0;p<D;++p)z[p]=.5+.5*std::tanh(v[p]);
        double best=-1.e80,runner=best;
        int k=-1,j=-1;
        for(int i=0;i<M;++i)if(b[i].n){
            double score=0.;
            if(id==148){
                double logdet=0,d=0;
                for(int p=0;p<D;++p){
                    const double var=(.075+b[i].scatter[p])/(2.+b[i].n)+.002;
                    logdet+=log(var);
                    d+=sq(z[p]-b[i].x[p])/var;
                }
                if(d>11.1)continue;
                score=log(b[i].n)-.5*(logdet+d);
            }else{
                double match=0,box=0;
                for(int p=0;p<D;++p){
                    match+=1.+min(lo[i][p],z[p])-max(hi[i][p],z[p]);
                    box+=1.+lo[i][p]-hi[i][p];
                }
                if(match<D*vigilance)continue;
                score=match/(box+.015);
            }
            if(score>best){runner=best;j=k;best=score;k=i;}
            else if(score>runner){runner=score;j=i;}
        }
        if(k<0){
            k=weakest();
            fresh(k,z,t);
            lo[k]=hi[k]=z;
            for(int i=0;i<M;++i)links[k][i]=links[i][k]=false;
        }else{
            b[k].add(z,t);
            if(id!=148)for(int p=0;p<D;++p){
                lo[k][p]=min(lo[k][p],z[p]);hi[k][p]=max(hi[k][p],z[p]);
            }
            if(id==144 && j>=0){
                links[k][j]=links[j][k]=true;
                for(int p=0;p<D;++p){
                    lo[j][p]+=.2*min(0.,z[p]-lo[j][p]);hi[j][p]+=.2*max(0.,z[p]-hi[j][p]);
                }
            }
        }
        if(id==144 && !(t%16)){
            Groups groups;
            for(int i=0;i<M;++i)if(b[i].n){
                if(b[i].n<3 && t-b[i].last>64){b[i]=Ball{};continue;}
                for(int h=0;h<i;++h)if(b[h].n && links[h][i])groups.link(h,i);
            }
            remap(groups);
        }
        return k;
    }
};

struct Gas : Pool {
    int edge[M][M]{},steps=0;
    double errors[M]{},firing[M]{};
    int create(const Vec& x,int t){
        int i=!b[0].n?0:weakest();
        fresh(i,x,t);errors[i]=0;firing[i]=1;
        for(int j=0;j<M;++j)edge[i][j]=edge[j][i]=0;
        return i;
    }
    void join(int i,int j,int age=1){edge[i][j]=edge[j][i]=age;}
    double threshold(int i)const{
        double largest=0,nearest=1.e80;
        for(int j=0;j<M;++j)if(i!=j && b[j].n){
            const double d=norm2(b[i].x,b[j].x);
            if(edge[i][j])largest=max(largest,d);
            nearest=min(nearest,d);
        }
        return max(.06,largest>0?largest:nearest);
    }
    int step(int id,const Vec& v,int t){
        ++steps;
        if(steps<=2 || (id==147 && steps<=K))return label[create(v,t)];
        double q,r;
        const int i=nearest(v,q),j=nearest(v,r,i);
        if(i<0 || j<0)return label[create(v,t)];
        if(id==147){
            double distance[K];
            for(int h=0;h<K;++h)distance[h]=norm2(v,b[h].x);
            for(int h=0;h<K;++h){
                int rank=0;
                for(int k=0;k<K;++k)rank+=distance[k]<distance[h];
                move_to(b[h].x,v,.065*exp(-rank/.62));
            }
            return label[i];
        }
        if(id==149 && (q>threshold(i) || r>threshold(j)))return label[create(v,t)];
        for(int h=0;h<M;++h)if(edge[i][h])join(i,h,edge[i][h]>32?0:edge[i][h]+1);
        if(id==142 && q>.44 && firing[i]<.24 && !b[weakest()].n){
            Vec mid=b[i].x;
            move_to(mid,v,.5);
            int k=create(mid,t);
            join(i,j,0);join(i,k);join(j,k);
            return label[k];
        }
        join(i,j);
        errors[i]+=q;
        b[i].n++;b[i].last=t;
        if(id==142)firing[i]+=.16*(.08-firing[i]);
        const double eta=id==142?.4*firing[i]:(id==149?1./b[i].n:.12);
        move_to(b[i].x,v,eta);
        for(int k=0;k<M;++k)if(edge[i][k]){
            if(id==142)firing[k]+=.06*(.1-firing[k]);
            move_to(b[k].x,v,id==142?.04*firing[k]:(id==149?.01*eta:.009));
        }
        if(id==141){
            for(double& z:errors)z*=.995;
            if(steps%40==0 && !b[weakest()].n){
                int a=int(std::max_element(errors,errors+M)-errors),c=-1;
                for(int k=0;k<M;++k)if(edge[a][k] && (c<0||errors[k]>errors[c]))c=k;
                if(c>=0){
                    Vec mid=b[a].x;
                    move_to(mid,b[c].x,.5);
                    int k=create(mid,t);
                    join(a,c,0);join(a,k);join(c,k);
                    errors[a]*=.5;errors[c]*=.5;errors[k]=errors[a];
                }
            }
        }
        if(steps%32==0)for(int k=0;k<M;++k)if(k!=i && k!=j && b[k].n){
            const int degree=std::count_if(edge[k],edge[k]+M,[](int z){return z>0;});
            if(degree==0 || (id==149 && degree==1 && t-b[k].last>64)){
                b[k]=Ball{};errors[k]=0;
                for(int a=0;a<M;++a)join(k,a,0);
            }
        }
        return label[i];
    }
};

inline double edit_cost(double v,double a,double b){
    return .25+((v-a)*(v-b)<=0?0:min(std::abs(v-a),std::abs(v-b)));
}
inline double elastic(const Curve& x,const Curve& y,bool msm,Curve* aligned=nullptr,Curve* mass=nullptr){
    double p[H][H];
    unsigned char pred[H][H];
    p[0][0]=msm?std::abs(x[0]-y[0]):sq(x[0]-y[0]);
    for(int i=0;i<H;++i)for(int j=0;j<H;++j)if(i||j){
        const double e=msm?std::abs(x[i]-y[j]):sq(x[i]-y[j]);
        const double a=i&&j?p[i-1][j-1]+e:1.e90;
        const double b=i?p[i-1][j]+(msm?edit_cost(x[i],x[i-1],y[j]):e):1.e90;
        const double c=j?p[i][j-1]+(msm?edit_cost(y[j],x[i],y[j-1]):e):1.e90;
        p[i][j]=min(a,min(b,c));
        if(aligned)pred[i][j]=a<=min(b,c)?0:(b<=c?1:2);
    }
    if(aligned){
        int i=H-1,j=H-1;
        aligned->fill(0.);
        int count[H]{};
        while(true){
            (*aligned)[i]+=y[j];++count[i];
            if(!(i||j))break;
            const int d=pred[i][j];
            if(d!=1)--j;
            if(d!=2)--i;
        }
        for(int n=0;n<H;++n){
            (*aligned)[n]/=count[n];
            if(mass)(*mass)[n]=count[n];
        }
    }
    return p[H-1][H-1];
}

struct Medoids {
    Curve p[K][3]{},warm[20]{};
    double votes[K][3]{};
    int recent[K]{},n=0;
    int step(const Curve& y,Rng& rng){
        if(n<20){
            warm[n++]=y;
            if(n<20)return -1;
            double near[20];std::fill_n(near,20,1.e90);
            int j=int(rng()%20);
            for(int k=0;k<K;++k){
                p[k][0]=warm[j];
                std::pair<double,int> distances[20];
                for(int i=0;i<20;++i){
                    const double d=norm2(warm[j],warm[i]);
                    near[i]=min(near[i],d);
                    distances[i]={d,i};
                }
                std::partial_sort(distances,distances+3,distances+20);
                for(int h=1;h<3;++h)p[k][h]=warm[distances[h].second];
                j=int(std::max_element(near,near+20)-near);
            }
        }
        int w=0,u=0;
        double best=1.e80;
        for(int k=0;k<K;++k){
            double ds[3];
            for(int j=0;j<3;++j)ds[j]=sqrt(norm2(y,p[k][j]));
            const double loss=ds[0]+ds[1]+ds[2];
            if(loss<best){best=loss;w=k;u=int(std::min_element(ds,ds+3)-ds);}
        }
        int loser=-1;
        for(int j=0;j<3;++j){
            votes[w][j]*=.975;
            votes[w][j]+=u==j;
            if(recent[w]!=j && (loser<0 || votes[w][j]<votes[w][loser]))loser=j;
        }
        p[w][loser]=y;votes[w][loser]=0;recent[w]=loser;
        return w;
    }
};

struct Som {
    Curve p[K]{};
    int count=0;
    double stepn[K]{};
    int step(const Curve& x,bool msm,Rng& rng) {
        double cost=1.e80;int w=0;
        for(int i=0;i<count;++i){
            const double d=elastic(p[i],x,msm);
            if(d<cost){cost=d;w=i;}
        }
        if(count<K && cost>(msm?2.:1.3)){
            p[count]=x;
            return count++;
        }
        if(msm){
            Curve target;
            elastic(p[w],x,true,&target);
            double eta=.1*(.75+.5*random01(rng))/sqrt(1.+.002*(++stepn[w]));
            for(int j=0;j<H;++j)p[w][j]+=eta*((target[j]>p[w][j])-(target[j]<p[w][j]));
        }else for(int i=0;i<count;++i){
            const int map_dist=((w^i)&1)+((w^i)>>1);
            const double eta=map_dist==0?.12:(map_dist==1?.024:.004);
            move_to(p[i],x,eta);
        }
        return w;
    }
};

struct DenoisingMap {
    double enc[D][H]{},bias[D]{};
    Vec nodes[12]{};
    int visits[12]{};
    double error[12]{};
    int length=2;
    bool init=false;
    int step(const Curve& x,Rng& r){
        if(!init){
            for(auto& row:enc)for(double& y:row)y=random01(r)-.5;
            for(int i=0;i<2;++i)for(double& y:nodes[i])y=.15*(random01(r)-.5);
            init=true;
        }
        Curve input=x,recon{};
        input[r()%H]=0;
        Vec hidden{};
        for(int i=0;i<D;++i){
            double z=bias[i];
            for(int j=0;j<H;++j)z+=enc[i][j]*input[j];
            hidden[i]=std::tanh(z);
            for(int j=0;j<H;++j)recon[j]+=enc[i][j]*hidden[i];
        }
        for(int j=0;j<H;++j)recon[j]=std::clamp(x[j]-recon[j],-2.,2.);
        for(int i=0;i<D;++i){
            double delta=0;
            for(int j=0;j<H;++j)delta+=recon[j]*enc[i][j];
            delta*=1.-sq(hidden[i]);
            bias[i]+=.003*delta;
            for(int j=0;j<H;++j)enc[i][j]+= .003*(delta*input[j]+hidden[i]*recon[j]);
        }
        double best=1.e80;int winner=0;
        for(int k=0;k<length;++k)if(norm2(nodes[k],hidden)<best){
            best=norm2(nodes[k],hidden);winner=k;
        }
        error[winner]+=.18*(best-error[winner]);
        if(++visits[winner]>12 && error[winner]>.14 && length<4){
            winner=length++;
            nodes[winner]=hidden;
        }
        for(int k=0;k<length;++k)move_to(nodes[k],hidden,k==winner?.09:.009/(1+std::abs(k-winner)));
        int leaf=4+2*winner;
        if(!visits[leaf] && visits[winner]>40 && error[winner]>.075){
            nodes[leaf]=nodes[winner];nodes[leaf+1]=hidden;visits[leaf]=1;
        }
        if(visits[leaf]){
            if(norm2(nodes[leaf+1],hidden)<norm2(nodes[leaf],hidden))++leaf;
            move_to(nodes[leaf],hidden,.08);
            return leaf;
        }
        return winner;
    }
};

inline double sigmoid(double x){return 1./(1.+exp(-std::clamp(x,-30.,30.)));}
inline double softmax(Vec& x){
    double high=*std::max_element(x.begin(),x.end()),s=0.;
    for(double& v:x){v=exp(v-high);s+=v;}
    for(double& v:x)v/=s;
    return log(s)+high;
}
inline int argmax(const Vec& x){return int(std::max_element(x.begin(),x.end())-x.begin());}

struct Encoder {
    Vec rec[D]{},bias{},in{},order{},classif[K]{};
    Curve decode[D]{},disc{};
    Vec latent[H+1]{},bank[8]{},post[8]{};
    int steps=0;
    Centers centers;
    void init(Rng& r){
        for(int i=0;i<D;++i){
            in[i]=1.4*random01(r)-.7;
            order[i]=random01(r)-.5;
            for(int j=0;j<D;++j){
                rec[i][j]=(i==j?.6:0.)+.4*(random01(r)-.5);
                classif[i][j]=random01(r)-.5;
            }
            for(double& y:decode[i])y=.65*(random01(r)-.5);
        }
    }
    Vec encode(const Curve& x){
        for(int t=0;t<H;++t)for(int j=0;j<D;++j){
            double z=bias[j]+in[j]*x[t];
            for(int p=0;p<D;++p)z+=rec[j][p]*latent[t][p];
            latent[t+1][j]=std::tanh(z);
        }
        Vec y{};
        for(int t=1;t<=H;++t)for(int j=0;j<D;++j)y[j]+=latent[t][j]/H;
        return y;
    }
    void back(const Curve& x,const Vec& error){
        Vec delta{},grad[D]{},db{},di{};
        for(int t=H-1;t>=0;--t){
            Vec prev{};
            for(int j=0;j<D;++j){
                const double g=(delta[j]+error[j]/H)*(1.-sq(latent[t+1][j]));
                db[j]+=g;di[j]+=x[t]*g;
                for(int p=0;p<D;++p){
                    prev[p]+=rec[j][p]*g;
                    grad[j][p]+=g*latent[t][p];
                }
            }
            delta=prev;
        }
        for(int i=0;i<D;++i){
            bias[i]+=std::clamp(.004*db[i],-.01,.01);
            in[i]+=std::clamp(.004*di[i],-.01,.01);
            for(int p=0;p<D;++p)rec[i][p]=std::clamp(rec[i][p]+.004*grad[i][p],-1.,1.);
        }
    }
    int divergence(const Vec& z,Vec& g){
        Vec probs{};
        for(int i=0;i<K;++i)
            probs[i]=std::inner_product(classif[i].begin(),classif[i].end(),z.begin(),0.);
        softmax(probs);
        const int n=min(8,steps+1),idx=steps%8;
        bank[idx]=z;post[idx]=probs;
        double gram[K][K]{},last[K]{};
        for(int a=0;a<n;++a)for(int b=0;b<n;++b){
            const double affinity=exp(-norm2(bank[a],bank[b])/.36);
            for(int i=0;i<K;++i){
                const double left=affinity*post[a][i];
                if(b==idx)last[i]+=left;
                for(int j=0;j<K;++j)gram[i][j]+=left*post[b][j];
            }
        }
        Vec grad{};
        for(int i=0;i<K;++i){
            for(int j=0;j<K;++j)if(i!=j){
                const double w=1./sqrt(max(1.e-12,gram[i][i]*gram[j][j]));
                grad[i]+=w*(last[j]-last[i]*gram[i][j]/max(1.e-10,gram[i][i]));
            }
            grad[i]+=.02*(1.-2.*probs[i]);
        }
        const double avg=std::inner_product(grad.begin(),grad.end(),probs.begin(),0.);
        for(int i=0;i<K;++i){
            const double d=(avg-grad[i])*probs[i];
            for(int p=0;p<D;++p){
                g[p]+=d*classif[i][p];
                classif[i][p]+=.05*d*z[p];
            }
        }
        return argmax(probs);
    }
    int step(int id,const Curve& x,Rng& r){
        if(!steps)init(r);
        Curve input=x;
        int erase=-1;
        if(id==152 && (r()&1))std::shuffle(input.begin(),input.end(),r);
        if(id==153)for(double& y:input)y+=.2*(random01(r)-.5);
        if(id==154){erase=int(r()%H);input[erase]=0.;}
        const Vec reference=encode(x);
        const Vec z=encode(input);
        Vec g{};
        const int k=id==155?divergence(reference,g):centers.update(reference,.5);
        for(int p=0;p<H;++p){
            double estimate=0;
            for(int j=0;j<D;++j)estimate+=decode[j][p]*z[j];
            double d=std::clamp(x[p]-estimate,-2.,2.);
            if(id==154){
                const double prior=disc[p];
                const double observed=p==erase?estimate:x[p];
                const double prob=sigmoid(prior*observed);
                disc[p]+=.012*(double(p!=erase)-prob)*observed;
                if(p==erase)d+=.2*(1.-prob)*prior;
            }
            for(int j=0;j<D;++j){
                g[j]+=d*decode[j][p]/H;
                decode[j][p]+=.012*d*z[j];
            }
        }
        if(id!=155)for(int j=0;j<D;++j)g[j]+=.16*(centers.x[k][j]-z[j]);
        if(id==152){
            const double p=sigmoid(std::inner_product(order.begin(),order.end(),z.begin(),0.));
            const double d=double(input==x)-p;
            for(int j=0;j<D;++j){g[j]+=.08*d*order[j];order[j]+=.02*d*z[j];}
        }else if(id==153){
            Vec logits{};
            const int targets=min(K,steps+1);
            logits.fill(-std::numeric_limits<double>::infinity());
            for(int i=0;i<targets;++i){
                const Vec& target=i==0?reference:bank[(steps+8-i)%8];
                logits[i]=-norm2(z,target)/.18;
            }
            softmax(logits);
            Vec groups{};
            for(int i=0;i<centers.count;++i)groups[i]=-norm2(z,centers.x[i])/.25;
            for(int i=centers.count;i<K;++i)groups[i]=-std::numeric_limits<double>::infinity();
            softmax(groups);
            for(int i=0;i<K;++i){
                if(i<targets){
                    const Vec& target=i==0?reference:bank[(steps+8-i)%8];
                    for(int j=0;j<D;++j)g[j]+=.35*(double(i==0)-logits[i])*(target[j]-z[j]);
                }
                if(i<centers.count)for(int j=0;j<D;++j)g[j]+=.25*(double(i==k)-groups[i])*(centers.x[i][j]-z[j]);
            }
            bank[steps%8]=reference;
        }
        back(input,g);
        ++steps;
        return k;
    }
};

struct Variational {
    Curve enc[D]{},dec[D]{};
    Vec logvar{},centers[K]{},variance[K]{},weights{};
    bool init=false;
    int step(const Curve& x,Rng& rng){
        if(!init){
            for(int i=0;i<D;++i){
                logvar[i]=-2.8;
                weights[i]=1.;
                variance[i].fill(.2);
                for(double& v:centers[i])v=random01(rng)-.5;
                for(int j=0;j<H;++j)enc[i][j]=dec[i][j]=.8*(random01(rng)-.5);
            }
            init=true;
        }
        Vec mean{},sample{},s2{},prob{},g{};
        std::normal_distribution<double> gauss;
        for(int i=0;i<D;++i){
            mean[i]=std::tanh(std::inner_product(x.begin(),x.end(),enc[i].begin(),0.));
            s2[i]=exp(logvar[i]);
            sample[i]=mean[i]+sqrt(s2[i])*gauss(rng);
        }
        for(int k=0;k<K;++k){
            prob[k]=log(weights[k]);
            for(int i=0;i<D;++i)prob[k]-=.5*(log(variance[k][i])+(s2[i]+sq(mean[i]-centers[k][i]))/variance[k][i]);
        }
        softmax(prob);
        for(int j=0;j<H;++j){
            double pred=0;
            for(int i=0;i<D;++i)pred+=dec[i][j]*sample[i];
            const double e=std::clamp(x[j]-pred,-2.,2.);
            for(int i=0;i<D;++i){g[i]+=dec[i][j]*e;dec[i][j]+=.005*e*sample[i];}
        }
        for(int i=0;i<D;++i){
            double gm=0,gv=0;
            for(int k=0;k<K;++k){
                const double delta=mean[i]-centers[k][i];
                gm-=prob[k]*delta/variance[k][i];
                gv+=.5*prob[k]*(1.-s2[i]/variance[k][i]);
                centers[k][i]+=.027*prob[k]*delta;
                variance[k][i]=max(.03,variance[k][i]+.027*prob[k]*(sq(delta)+s2[i]-variance[k][i]));
            }
            logvar[i]=std::clamp(logvar[i]+.002*(.5*g[i]*(sample[i]-mean[i])+.08*gv),-5.,-.8);
            for(int j=0;j<H;++j)enc[i][j]=std::clamp(enc[i][j]+.003*(g[i]+.08*gm)*(1.-sq(mean[i]))*x[j],-2.,2.);
            weights[i]=.99*weights[i]+prob[i]+.001;
        }
        return argmax(prob);
    }
};

struct Representation {
    array<double,3> kernel[12]{};
    double offset[12]{};
    bool init=false;
    Centers c;
    int step(int id,const Curve& x,Rng& r){
        if(!init){
            for(int j=0;j<12;++j){
                const int start=int(r()%(H-2));
                for(int h=0;h<3;++h)kernel[j][h]=id==151?random01(r)*2.-1.:x[start+h]+.15*(random01(r)-.5);
                offset[j]=random01(r)-.5;
            }
            init=true;
        }
        Vec feature{};
        int index[D]{};
        for(int q=0;q<(id==151?12:D);++q){
            const int gap=id==151?1+q%2:1;
            double best=1.e80;
            for(int j=0;j<H-2*gap;++j){
                double value=0;
                for(int h=0;h<3;++h)
                    value+=id==151?kernel[q][h]*x[j+gap*h]:sq(kernel[q][h]-x[j+h]);
                if(id==151)feature[q%D]+=double(value>offset[q])/(H-2*gap);
                else if(value<best){best=value;index[q]=j;}
            }
            if(id==157)feature[q]=sqrt(best+.0001);
        }
        const int w=c.update(feature,.52);
        if(id==157){
            double other=1.e90;
            int k=-1;
            for(int j=0;j<c.count;++j)if(j!=w && norm2(feature,c.x[j])<other){other=norm2(feature,c.x[j]);k=j;}
            for(int i=0;i<D;++i){
                double g=c.x[w][i]-feature[i];
                if(k>=0 && other<1.)g+=.25*(feature[i]-c.x[k][i]);
                for(int h=0;h<3;++h){
                    double diversity=0;
                    for(int j=0;j<D;++j)if(i!=j)diversity+=(kernel[i][h]-kernel[j][h])*exp(-norm2(kernel[i],kernel[j]));
                    kernel[i][h]+=.014*g*(kernel[i][h]-x[index[i]+h])/feature[i]+.002*(diversity-.25*kernel[i][h]);
                }
            }
        }
        return w;
    }
};

struct Archive : Pool {
    Curve p[M]{};
    double dist[M][M]{};
    int steps=0;
    static double profile(const Curve& x,const Curve& y){
        double minima[2][H-2];
        for(auto& row:minima)std::fill_n(row,H-2,1.e90);
        for(int i=0;i<H-2;++i)for(int j=0;j<H-2;++j){
            double z=sq(x[i]-y[j])+sq(x[i+1]-y[j+1])+sq(x[i+2]-y[j+2]);
            minima[0][i]=min(minima[0][i],z);
            minima[1][j]=min(minima[1][j],z);
        }
        double s=0.;
        for(auto& row:minima)for(double d:row)s+=sqrt(d);
        return s/(2.*(H-2));
    }
    void peaks(int n,Groups& g){
        double density[M]{},value[M]{};
        int parent[M]{};
        for(int i=0;i<n;++i)for(int j=0;j<n;++j)density[i]+=dist[i][j]<1.22;
        for(int i=0;i<n;++i){
            double nearest=1.e90,furthest=0;
            parent[i]=i;
            for(int j=0;j<n;++j){
                furthest=max(furthest,dist[i][j]);
                if((density[j]>density[i] || (density[j]==density[i] && j<i))&&dist[i][j]<nearest){
                    nearest=dist[i][j];parent[i]=j;
                }
            }
            value[i]=density[i]*(i==parent[i]?furthest:nearest);
        }
        for(int k=0;k<min(n,K);++k){
            int i=int(std::max_element(value,value+n)-value);
            if(value[i]<=0.)break;
            parent[i]=i;value[i]=-1.;
        }
        for(int i=0;i<n;++i)g.link(i,parent[i]);
    }
    void communities(int n,Groups& g){
        double links[M][M]{},degree[M]{},volume[M]{},total=0.;
        int group[M];
        for(int i=0;i<n;++i){
            group[i]=i;
            double near[3]={1.e90,1.e90,1.e90};
            for(int j=0;j<n;++j)if(i!=j){
                double v=dist[i][j];
                for(double& h:near)if(v<h)std::swap(h,v);
            }
            for(int j=0;j<n;++j)if(i!=j && dist[i][j]<=near[2])
                links[j][i]=links[i][j]=exp(-dist[i][j]);
        }
        for(int i=0;i<n;++i){
            degree[i]=volume[i]=std::accumulate(links[i],links[i]+n,0.);
            total+=degree[i];
        }
        if(total<1.e-12)return;
        for(int pass=0;pass<4;++pass)for(int i=0;i<n;++i){
            double weights[M]{};
            for(int j=0;j<n;++j)weights[group[j]]+=links[i][j];
            volume[group[i]]-=degree[i];
            int best=group[i];double score=0.;
            for(int j=0;j<n;++j)if(weights[j]>0){
                const double gain=weights[j]-degree[i]*volume[j]/total;
                if(gain>score){score=gain;best=j;}
            }
            group[i]=best;
            volume[best]+=degree[i];
        }
        for(int i=0;i<n;++i)for(int j=0;j<i;++j)if(group[i]==group[j])g.link(i,j);
    }
    int step(int id,const Curve& seq,int t){
        int n=min(M,(steps+3)/4);
        const int next=(steps/4)%M;
        if(++steps%4==1){
            n=min(M,n+1);
            fresh(next,Vec{},t);
            p[next]=seq;
            for(int j=0;j<n;++j)if(j!=next){
                const double d=id==159?elastic(p[j],seq,false):profile(p[j],seq);
                dist[next][j]=dist[j][next]=d;
            }
            Groups groups;
            if(id==159)peaks(n,groups);else communities(n,groups);
            remap(groups);
            return label[next];
        }
        double best=1.e90;int k=0;
        for(int i=0;i<n;++i){
            if(id==159 && sq(p[i][0]-seq[0])+sq(p[i][H-1]-seq[H-1])>=best)continue;
            double d=id==159?elastic(p[i],seq,false):profile(p[i],seq);
            if(d<best){best=d;k=i;}
        }
        return label[k];
    }
};

struct ShortFuzzy {
    Curve p[K]{};
    double mass[K]{};
    int count=0;
    int step(const Curve& x){
        Curve delta{};
        for(int j=1;j<H;++j)delta[j]=x[j]-x[j-1];
        Vec v{};double z=0.;
        int best=0;
        for(int i=0;i<count;++i){
            v[i]=1./(1.e-7+norm2(p[i],delta));z+=v[i];
            if(v[i]>v[best])best=i;
        }
        if(count<K && (!count || v[best]<1.)){
            mass[count]=1.;
            p[count]=delta;
            return count++;
        }
        for(int i=0;i<count;++i){
            const double w=sq(v[i]/z);
            mass[i]=.99*mass[i]+w;
            move_to(p[i],delta,w/mass[i]);
        }
        return best;
    }
};

struct Mixture {
    Vec intercept{},a{},b{},weight{},var{};
    bool initialized=false;
    int step(int id,const Curve& x,Rng& r){
        if(!initialized){
            for(int k=0;k<K;++k){
                a[k]=id==163?.4*(random01(r)-.5):.25*(k-1.5);
                b[k]=id==163?0.:.08*(1.5-k);
                var[k]=.08*std::exp(.9*k);
                weight[k]=1.;
            }
            initialized=true;
        }
        Vec p{},dmu{},da{},db{},loss{};
        for(int k=0;k<K;++k){
            double prev=0.,res=0.;
            if(id==162){
                double dx=0.,dy=0.,dz=0.;
                for(double y:x){
                    const double err=y-intercept[k]-a[k]*prev-b[k]*res;
                    dx=1.-b[k]*dx;
                    dy=prev-b[k]*dy;
                    dz=res-b[k]*dz;
                    dmu[k]+=err*dx;da[k]+=err*dy;db[k]+=err*dz;
                    loss[k]+=err*err;
                    prev=y;res=err;
                }
                p[k]=log(weight[k])-.5*(H*log(var[k])+loss[k]/var[k]);
            }else{
                double sum=0,slope=0,slope2=0,l2=0;
                for(int j=0;j<H;++j){
                    const double u=(2.*j-H+1)/H;
                    const double e=x[j]-intercept[k]-a[k]*u;
                    sum+=e;slope+=u*e;slope2+=u*u;l2+=e*e;
                }
                const double v=var[k],random_intercept=.15,random_slope=.075;
                const double mu=sum/(v/random_intercept+H),beta=slope/(v/random_slope+slope2);
                dmu[k]=sum-H*mu;da[k]=slope-slope2*beta;
                loss[k]=max(0.,l2-sum*mu-slope*beta);
                p[k]=log(weight[k])-.5*(H*log(v)+std::log1p(H*random_intercept/v)+std::log1p(slope2*random_slope/v)+loss[k]/v);
            }
        }
        softmax(p);
        for(int k=0;k<K;++k){
            weight[k]=.99*weight[k]+p[k]+.002;
            var[k]=std::clamp(var[k]+.035*p[k]*(loss[k]/H-var[k]),.015,36.);
            const double eta=.045*p[k]/H;
            intercept[k]=std::clamp(intercept[k]+eta*dmu[k],-12.,12.);
            a[k]=std::clamp(a[k]+eta*da[k],-.9,.9);
            b[k]=std::clamp(b[k]+eta*db[k],-.8,.8);
        }
        return argmax(p);
    }
};

struct MarkovPanel {
    double counts[K][3][3][3]{},mass[K]{};
    int steps=0;
    int step(const Input& a,int t,int width){
        const int channels=min(a.d,3);
        double transitions[3][3][3]{};
        for(int p=0;p<channels;++p){
            double s=0.;
            for(int i=t+1-width;i<=t;++i)s+=sq(a(i,p));
            const double thr=.45*sqrt(s/width);
            int prev=-1;
            for(int i=t+1-width;i<=t;++i){
                const int q=(a(i,p)>thr?2:(a(i,p)<-thr?0:1));
                if(prev>=0)transitions[p][prev][q]++;
                prev=q;
            }
        }
        Vec score{};
        for(int k=0;k<K;++k){
            score[k]=log(1.+mass[k]);
            for(int p=0;p<channels;++p)for(int i=0;i<3;++i){
                const double denom=3.+std::accumulate(counts[k][p][i],counts[k][p][i]+3,0.);
                for(int j=0;j<3;++j)if(transitions[p][i][j])
                    score[k]+=transitions[p][i][j]*log((1.+counts[k][p][i][j])/denom);
            }
        }
        int k=argmax(score);
        if(steps<K*3)k=steps/3;
        ++steps;
        mass[k]++;
        for(int p=0;p<channels;++p)for(int i=0;i<3;++i)for(int j=0;j<3;++j)
            counts[k][p][i][j]=.985*counts[k][p][i][j]+transitions[p][i][j];
        return k;
    }
};

struct GP {
    Curve transform[H]{},spectrum{},sum[M]{};
    double mass[M]{},norm[M]{},logtree[M]{};
    int size=0;
    GP(){
        const double pi=std::numbers::pi;
        for(int j=0;j<H;++j){
            spectrum[j]=2.5*exp(-.18*j*j)+.01;
            for(int k=0;k<H;++k)transform[j][k]=sqrt((j?2.:1.)/H)*std::cos(pi*(k+.5)*j/H);
        }
    }
    double evidence(double n,const Curve& y,double l2)const{
        constexpr double noise=.28;
        double result=l2/noise;
        for(int i=0;i<H;++i)result+=std::log1p(n*spectrum[i]/noise)-sq(y[i])*spectrum[i]/(noise*(noise+n*spectrum[i]));
        return -.5*result;
    }
    int step(int id,const Curve& x){
        Curve z{};
        for(int j=0;j<H;++j)z[j]=std::inner_product(transform[j].begin(),transform[j].end(),x.begin(),0.);
        const double l2=std::inner_product(z.begin(),z.end(),z.begin(),0.);
        int winner=0;
        double best=-1.e90,merged=0.;
        const double fresh=evidence(1.,z,l2)+log(.35);
        for(int j=0;j<size;++j){
            const double n=mass[j];
            double s=log(n);
            if(id==165){
                for(int h=0;h<H;++h){
                    const double var=.28/(n+.28/spectrum[h]);
                    s-=.5*(log(1.+var/.28)+sq(z[h]-sum[j][h]*var/.28)/(.28+var));
                }
            }else{
                Curve both=sum[j];
                for(int h=0;h<H;++h)both[h]+=z[h];
                s=log(.35)+std::lgamma(n+1.)+evidence(n+1,both,norm[j]+l2)-logtree[j];
            }
            if(s>best){best=s;winner=j;}
        }
        if(size<M && fresh>best)winner=size++;
        if(id==166){
            if(!mass[winner])merged=fresh;
            else merged=logtree[winner]+max(fresh,best)+std::log1p(exp(-std::abs(fresh-best)));
            logtree[winner]=merged;
        }
        mass[winner]+=1.;
        norm[winner]+=l2;
        for(int h=0;h<H;++h)sum[winner][h]+=z[h];
        return winner;
    }
};

struct Processes {
    using Hist=array<double,26>;
    Hist proto[K]{};
    double mass[K]{};
    int count=0;
    int step(const Window& w){
        Hist h{};
        for(int base=2,offset=0;base<=4;base+=2){
            for(int len=1;len<=2;++len){
                for(int i=0;i+len<=w.size;++i){
                    int q=0;
                    for(int j=0;j<len;++j){
                        double x=w.scaled[i+j];
                        const int cell=base==2?int(x>0):int(x>0)+int(x>.8)+int(x>-.8);
                        q=q*base+cell;
                    }
                    h[offset+q]+=1./((w.size+1-len)*len*(len+1)*base);
                }
                offset+=len==2?base*base:base;
            }
        }
        int k=0;double best=1.e90;
        for(int j=0;j<count;++j){
            double d=0.;
            for(int i=0;i<26;++i)d+=std::abs(proto[j][i]-h[i]);
            if(d<best){best=d;k=j;}
        }
        if(count<K && best>.28){
            proto[count]=h;mass[count]=1.;
            return count++;
        }
        move_to(proto[k],h,1./min(90.,++mass[k]));
        return k;
    }
};

struct Catch {
    using Features=array<double,22>;
    Features centers[K]{};
    double mass[K]{};
    int n=0;
    static double fluct(const double* x,int count,bool dfa){
        double path[33]{};
        for(int j=0;j<count;++j)path[j+1]=path[j]+x[j];
        double xx[16],yy[16];
        int m=0;
        for(int w=3;w<=count/2;++w){
            double s=0.;
            for(int j=0;j+w<=count;j+=w){
                const double slope=(path[j+w]-path[j])/w;
                double lo=0.,hi=0.;
                for(int p=1;p<w;++p){
                    const double e=path[j+p]-path[j]-p*slope;
                    if(dfa)s+=e*e/w;
                    else{lo=min(lo,e);hi=max(hi,e);}
                }
                if(!dfa)s+=sq(hi-lo);
            }
            xx[m]=log(w);yy[m]=.5*log(1.e-10+s/(count/w));++m;
        }
        auto error=[&](int i,int end){
            double sx=0.,sy=0.,sxx=0.,sxy=0.,syy=0.;
            const int z=end-i;
            for(;i<end;++i){sx+=xx[i];sy+=yy[i];sxx+=sq(xx[i]);sxy+=xx[i]*yy[i];syy+=sq(yy[i]);}
            return syy-sq(sy)/z-sq(sxy-sx*sy/z)/max(1.e-12,sxx-sq(sx)/z);
        };
        double minerr=1.e90,prop=0.;
        for(int i=2;i<m-1;++i){
            const double cost=error(0,i)+error(i,m);
            if(cost<minerr){minerr=cost;prop=double(i)/m;}
        }
        return prop;
    }
    int step(const Window& window){
        const int size=window.size;
        double x[32]{},dx[32]{},ac[32]{};
        const auto first=window.scaled.begin();
        double v=0;
        for(int i=0;i<size;++i)v+=sq(first[i]-window.mean);
        const double s=sqrt(v/(size-1)+1.e-14);
        double lo=1.e90,hi=-1.e90;
        for(int i=0;i<size;++i){
            x[i]=(first[i]-window.mean)/s;
            if(i)dx[i-1]=x[i]-x[i-1];
            lo=min(lo,x[i]);hi=max(hi,x[i]);
        }
        Features f{};
        for(int b:{5,10}){
            int bins[10]{};
            const double h=(hi-lo+.0000001)/b;
            for(int i=0;i<size;++i)++bins[int((x[i]-lo)/h)];
            const int idx=int(std::max_element(bins,bins+b)-bins);
            f[b==10]=.4*(lo+h*(idx+.5));
        }
        for(int k=0;k<size;++k)for(int j=k;j<size;++j)ac[k]+=x[j]*x[j-k]/size;
        int tau=1;
        while(tau<size-1 && ac[tau]>0)++tau;
        int falling=0,pos=0;
        for(int i=0;i<size;++i){
            pos=x[i]>0?pos+1:0;
            f[14]=max(f[14],double(pos)/size);
            if(i){
                falling=dx[i-1]<0?falling+1:0;
                f[2]=max(f[2],double(falling)/size);
                f[10]+=dx[i-1]*dx[i-1]*dx[i-1]/size;
                f[13]+=double(std::abs(dx[i-1])>.04)/(size-1);
            }
            if(i>=3)f[9]+=sq(x[i]-(x[i-1]+x[i-2]+x[i-3])/3.)/(size-3);
            if(i>0 && !f[5] && ac[i]<std::exp(-1.))f[5]=double(i)/size;
            if(i>1 && !f[6] && ac[i-2]>ac[i-1] && ac[i-1]<ac[i])f[6]=double(i-1)/size;
            if(i>1 && !f[12] && std::abs(ac[i-2])>std::abs(ac[i-1]) && std::abs(ac[i-1])<std::abs(ac[i]))f[12]=double(i-1)/size;
            if(i>2 && !f[21] && ac[i-1]>.01 && ac[i-1]>ac[i] && ac[i-1]>ac[i-2])f[21]=double(i-1)/size;
        }
        f[10]=std::tanh(f[10]);f[9]=.4*sqrt(f[9]);
        for(int h=0;h<2;++h){
            double medians[8]{};int m=0;
            for(int k=0;k<8;++k){
                int indices[32],z=0;
                for(int j=0;j<size;++j)if((h?-x[j]:x[j])>=.25*k)indices[z++]=j;
                if(z)medians[m++]=2.*indices[z/2]/size-1.;
            }
            std::sort(medians,medians+m);
            if(m)f[3+h]=medians[m/2];
        }
        double power[17]{},total=0.;
        for(int k=1;k<=size/2;++k){
            const double angle=2*std::numbers::pi*k/size;
            const double c=std::cos(angle),sine=std::sin(angle);
            double a=1,b=0,re=0,im=0;
            for(int i=0;i<size;++i){
                re+=a*x[i];im+=b*x[i];
                const double z=a*c-b*sine;b=b*c+a*sine;a=z;
            }
            power[k]=re*re+im*im;total+=power[k];
            if(k<=size/10)f[7]+=power[k];
        }
        f[7]/=total+1.e-12;
        double cum=0.;
        for(int k=1;k<=size/2;++k)if((cum+=power[k])>total/2){f[8]=2.*k/size;break;}
        double joint[5][5]{},left[5]{},right[5]{};
        double ordered[32];
        std::copy_n(x,size,ordered);std::sort(ordered,ordered+size);
        auto rank=[&](double v){return int(v>ordered[size/3])+int(v>ordered[2*size/3]);};
        auto bin=[&](double v){return int(5*(v-lo)/(hi-lo+.000001));};
        double pairs[3][3]{},trans[3][3]{};
        for(int i=0;i<size;++i){
            if(i>=2){int p=bin(x[i-2]),q=bin(x[i]);left[p]++;right[q]++;joint[p][q]++;}
            if(i)pairs[rank(x[i-1])][rank(x[i])]+=1./(size-1);
            if(i>=tau && !(i%tau))trans[rank(x[i-tau])][rank(x[i])]+=1./((size-1)/tau);
        }
        for(int i=0;i<5;++i)for(int j=0;j<5;++j)if(joint[i][j])
            f[11]+=joint[i][j]/(size-2)*log(joint[i][j]*(size-2)/(left[i]*right[j]));
        for(int j=0;j<3;++j){
            double a=0,b=0;
            for(int i=0;i<3;++i){
                if(pairs[i][j]>0)f[15]-=pairs[i][j]*log(pairs[i][j]);
                a+=trans[i][j];b+=sq(trans[i][j]);
            }
            f[20]+=.5*(b-a*a/3);
        }
        int lag=1;
        for(;lag<size-2;++lag){
            double q=0.;for(int i=lag;i<size-1;++i)q+=dx[i]*dx[i-lag];
            if(q<=0)break;
        }
        f[16]=std::tanh(double(lag)/tau);
        double avg=0,ds[32]{};
        const int shift=min(tau,size/3),m=size-shift-1;
        for(int i=0;i<m;++i){ds[i]=sqrt(sq(dx[i])+sq(dx[i+shift]));avg+=ds[i]/m;}
        for(int k=1;k<=4;++k){
            double p=0;for(int i=0;i<m;++i)p+=double(ds[i]<=avg*.5*k)/m;
            f[17]+=.25*std::abs(p-1.+exp(-.5*k));
        }
        f[18]=fluct(x,size,true);
        f[19]=fluct(x,size,false);
        double best=1.e90;int winner=0;
        for(int k=0;k<n;++k)if(norm2(f,centers[k])<best){best=norm2(f,centers[k]);winner=k;}
        if(n<K && best>1.3){centers[n]=f;mass[n]=1.;return n++;}
        move_to(centers[winner],f,1./min(120.,++mass[winner]));
        return winner;
    }
};

template<class Model,class Step>
inline void replay(const Input& a,Output& out,Step step){
    Model model{};
    Window w;
    const int width=a.config==0?16:(a.config==1?8:32);
    for(int t=0;t<a.n;++t)out.put(t,w.next(a,t,width)?step(model,w,t):-1);
}

struct Art {
    Resonance coarse,detail;
    int step(int id,const Vec& v,int t){
        int k=coarse.act(v,t,id,.72);
        if(id!=144 || coarse.b[k].n<3)return coarse.label[k]*2;
        int j=detail.act(v,t,id,.86);
        return detail.label[j]*2+1;
    }
};
}

inline bool clusters(int id,const Input& a,Output& out){
    using namespace regime_clusters;
    if(id<111 || id>168)return false;
    Rng rng(a.seed);
    if(id==111 || id==112 || id==113 || id==114 || id==126)
        replay<SummaryTree>(a,out,[id](auto& m,const Window& w,int t){return m.step(id,w.summary,t);});
    else if(id==115)replay<Coreset>(a,out,[&](auto& m,const Window& w,int t){return m.step(w.summary,t,rng);});
    else if(id==130 || id==133)
        replay<Evolution>(a,out,[&](auto& m,const Window& w,int t){return m.step(id,w.summary,t,rng);});
    else if(id==136)replay<Frame>(a,out,[](auto& m,const Window& w,int t){return m.step(w.summary,t);});
    else if(id<=137)replay<Density>(a,out,[id](auto& m,const Window& w,int t){return m.step(id,w.summary,t);});
    else if(id<=140)replay<Partition>(a,out,[id](auto& m,const Window& w,int t){return m.step(id,w.summary,t);});
    else if(id==143 || id==144 || id==148)
        replay<Art>(a,out,[id](auto& m,const Window& w,int t){return m.step(id,w.summary,t);});
    else if(id==145 || id==158)
        replay<Som>(a,out,[&](auto& m,const Window& w,int){return m.step(w.shape,id==158,rng);});
    else if(id==146)replay<DenoisingMap>(a,out,[&](auto& m,const Window& w,int){return m.step(w.shape,rng);});
    else if(id<=149)replay<Gas>(a,out,[id](auto& m,const Window& w,int t){return m.step(id,w.summary,t);});
    else if(id==150)replay<Medoids>(a,out,[&](auto& m,const Window& w,int){return m.step(w.shape,rng);});
    else if(id==151 || id==157)
        replay<Representation>(a,out,[&](auto& m,const Window& w,int){return m.step(id,w.shape,rng);});
    else if(id<=155)
        replay<Encoder>(a,out,[&](auto& m,const Window& w,int t){
            if(id!=154 || a.d==1)return m.step(id,w.shape,rng);
            return m.step(id,panel(a,w,t),rng);
        });
    else if(id==156)
        replay<Variational>(a,out,[&](auto& m,const Window& w,int){return m.step(w.shape,rng);});
    else if(id<=160)
        replay<Archive>(a,out,[id](auto& m,const Window& w,int t){return m.step(id,w.shape,t);});
    else if(id==161)replay<ShortFuzzy>(a,out,[](auto& m,const Window& w,int){return m.step(w.shape);});
    else if(id<=163)
        replay<Mixture>(a,out,[&](auto& m,const Window& w,int){return m.step(id,w.shape,rng);});
    else if(id==164)replay<MarkovPanel>(a,out,[&](auto& m,const Window& w,int t){return m.step(a,t,w.size);});
    else if(id<=166)replay<GP>(a,out,[id](auto& m,const Window& w,int){return m.step(id,w.shape);});
    else if(id==167)replay<Processes>(a,out,[](auto& m,const Window& w,int){return m.step(w);});
    else replay<Catch>(a,out,[](auto& m,const Window& w,int){return m.step(w);});
    return true;
}

inline std::map<int,std::string> cluster_methods(){
    return {
        {111,"This version uses a two-level clustering feature (CF) tree followed by weighted reclustering."},
        {112,"This adaptation combines discrete radius levels with recompression based on the increase in squared error."},
        {113,"This adaptation tracks time moments and pools six weighted snapshots directly, without differencing them."},
        {114,"This reduced implementation uses a two-level index of clustering features with time decay and uninterrupted insertions."},
        {115,"A binary hierarchy merges summaries of 16 centers using weighted sampling proportional to squared distance (D²)."},
        {116,"The implementation uses a radius test for absorption, tracks potential microclusters and rebuilds a density graph periodically."},
        {117,"Shared density weights record overlapping microclusters, which the algorithm periodically joins into larger groups."},
        {118,"A four-dimensional grid tracks decaying densities and links cells that share a face."},
        {119,"The implementation tracks core and shell membership, expires inactive microclusters and updates their links every eight steps."},
        {120,"This adaptation retains the original grid cell and recalculates each radius from local dispersion after an update."},
        {121,"The model uses decaying density estimates and a graph of links to the nearest denser microcluster."},
        {122,"This adaptation splits at histogram valleys, apportions the other features proportionally and merges nearby groups."},
        {123,"Third-neighbor radii guide lateral updates to neighboring microclusters and subsequent mergers."},
        {124,"This reduced model applies cohesion, alignment and separation rules to the movement of microclusters."},
        {125,"The implementation builds a minimum spanning tree over dense microclusters using an exhaustive neighbor search."},
        {126,"Exponential histograms store clustering features over a rolling horizon of 192 observations."},
        {127,"This adaptation combines local distance and within-group dispersion to set the density threshold."},
        {128,"The implementation uses normalized eccentricity and corrects cluster mass for estimated overlap."},
        {129,"This adaptation uses a bounded archive of inactive microclusters and reactivates them by distance."},
        {130,"A Page–Hinkley detector triggers evolutionary selection using an approximate silhouette score over microclusters."},
        {131,"This CFCP-inspired rule uses the 99th percentile of a four-dimensional chi-squared distribution, a variance floor of 0.01 and a radius cap of 0.85."},
        {132,"This reduced implementation uses mutual nearest neighbors and the number of neighbors shared by microclusters."},
        {133,"The implementation runs two rounds of evolutionary selection over five candidate partitions every eight steps."},
        {134,"The implementation constructs a mutual reachability tree and selects the cut with the highest global persistence score."},
        {135,"Local variances set preferred dimensions, and connectivity depends on projected distances in both directions."},
        {136,"Online Frame-Based Clustering (OFC) filters isolated observations before grouping each completed frame of eight windows."},
        {137,"The model checks all cluster spheres, shifts the chosen center and expands its radius up to the allowed threshold."},
        {138,"This dynamical Chinese restaurant process uses exponential decay and soft Gaussian updates across up to 16 components."},
        {139,"This version applies a reactivation penalty in blocks of eight steps during a single forward pass."},
        {140,"A recursive Chinese restaurant process tracks occupancy probabilities and the distribution of the group count up to 16."},
        {141,"The model inserts nodes according to accumulated error and returns the winning node’s label."},
        {142,"This implementation checks both activation and habituation before adding a node, with a limit of 16 nodes."},
        {143,"Fuzzy ART uses complement coding and fast learning to update category bounds."},
        {144,"Two vigilance levels control category selection, and the model connects the top two matching categories at each level."},
        {145,"Dynamic time warping (DTW) compares eight segments on a two-by-two self-organizing map."},
        {146,"This reduced version combines a masked autoencoder with an adaptive two-level map."},
        {147,"Four nodes update continuously with weights that decrease exponentially by distance rank."},
        {148,"Gaussian ART uses diagonal covariance estimates and a Mahalanobis distance threshold to assess category fit."},
        {149,"The single-layer adaptation returns node labels, applies a squared-distance floor of 0.06 and replaces the least supported node at capacity."},
        {150,"The implementation uses three medoids per state, decaying votes and Euclidean distance."},
        {151,"The reduced model aggregates the proportions of positive responses from 12 random convolutional filters."},
        {152,"Compact DTCR combines a simple recurrent encoder, reconstruction, order discrimination and incremental center updates."},
        {153,"Compact DTCC combines reconstruction with contrastive learning across augmented windows and cluster prototypes."},
        {154,"This compact version averages scaled channels and uses single-segment masking, adversarial imputation, reconstruction and incremental clustering on complete inputs."},
        {155,"The adaptation computes Cauchy–Schwarz divergence over eight recurrent representations and updates the latest output."},
        {156,"VaDE uses a tanh encoder, diagonal variances, latent sampling and an online Gaussian mixture."},
        {157,"This adaptation learns four subsequences using provisional cluster labels and a penalty that encourages diversity."},
        {158,"This online adaptation uses Move-Split-Merge (MSM) distance and a randomized step in the direction of the aligned mean."},
        {159,"This adaptation estimates density from squared DTW costs and applies an endpoint distance bound when assigning windows between updates."},
        {160,"A bidirectional matrix profile compares three-segment subsequences, and modularity guides the search for communities."},
        {161,"FSTS uses fuzzy membership with an exponent of two on slopes between eight segments."},
        {162,"The ARMA(1,1) mixture uses conditional likelihood and a weighted recursive gradient update."},
        {163,"The implementation analytically integrates random intercepts and slopes in a mixture of linear regressions."},
        {164,"MBCD updates Dirichlet transition counts sequentially for three levels on each of up to three channels."},
        {165,"A Dirichlet process mixture of Gaussian processes uses a fixed spectral kernel and sequential maximum a posteriori assignment."},
        {166,"Incremental Bayesian hierarchical clustering attaches each new leaf according to the probability of a merger."},
        {167,"Online clustering uses a distributional distance over one- and two-observation blocks at two levels of discretization."},
        {168,"This Catch22 adaptation uses simplified estimators and assigns each window to an incrementally updated center."}
    };
}
