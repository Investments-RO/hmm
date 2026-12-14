#pragma once
#include "api.hpp"

namespace regime_detectors {
using namespace std;
using Vec = array<double,3>;
using Mat = array<Vec,3>;
using Seq = array<double,64>;

inline double sq(double x) { return x*x; }
inline double norm2(Vec v) { return sq(v[0])+sq(v[1])+sq(v[2]); }
inline double dot(Vec a, Vec b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
inline Vec diff(Vec a, Vec b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2]}; }
inline Vec times(Vec a, double s) { return {a[0]*s,a[1]*s,a[2]*s}; }
inline Vec mul(const Mat &m, Vec x) { return {dot(m[0],x),dot(m[1],x),dot(m[2],x)}; }
inline Vec unit(Vec v) { return times(v,1/sqrt(norm2(v)+1e-20)); }
inline Vec principal(Mat m) {
    int pivot=0;
    for(int step=0;step<4;step++) {
        Mat gram{};
        pivot=0;
        for(int i=0;i<3;i++) {
            for(int j=0;j<=i;j++) gram[i][j]=gram[j][i]=dot(m[i],m[j]);
            if(gram[i][i]>gram[pivot][pivot]) pivot=i;
        }
        double scale=gram[pivot][pivot];
        if(scale<1e-300) return {};
        for(int i=0;i<3;i++) m[i]=times(gram[i],1./scale);
    }
    return unit(m[pivot]);
}

struct Moments {
    double s=0,q=0;
    int n=0;
    void add(double x) { s+=x; q+=x*x; ++n; }
    double mu() const { return s/max(n,1); }
    double sse() const { return max(0.,q-s*mu()); }
    double var() const { return sse()/max(1,n-1); }
};
struct Cumulative {
    double s[65],q[65];
    explicit Cumulative(const double* x,int n=64) {
        s[0]=q[0]=0;
        for(int i=0;i<n;i++) { s[i+1]=s[i]+x[i]; q[i+1]=q[i]+sq(x[i]); }
    }
    Moments operator()(int i,int j) const { return {s[j]-s[i],q[j]-q[i],j-i}; }
    double gain(int i,int k,int j) const {
        return sq((s[k]-s[i])*(j-i)-(s[j]-s[i])*(k-i))/((k-i)*(j-i)*(j-k));
    }
};
inline Mat cov(const Vec* x,int n,int d,Vec* center=nullptr) {
    Mat m{};
    Vec mean{};
    for(int i=1;i<n;i++)for(int j=0;j<d;j++)mean[j]+=x[i][j]-x[0][j];
    for(int j=0;j<d;j++)mean[j]=x[0][j]+mean[j]/n;
    for(int i=0;i<n;i++){
        Vec residual{};
        for(int j=0;j<d;j++){
            residual[j]=x[i][j]-mean[j];
            for(int k=0;k<=j;k++)m[j][k]+=residual[j]*residual[k];
        }
    }
    for(int j=0;j<d;j++) for(int k=0;k<=j;k++)
        m[k][j]=m[j][k]=m[j][k]/n;
    if(center)*center=mean;
    return m;
}
inline Mat inverse(Mat a,int d,double ridge) {
    Mat b{};
    for(int j=0;j<d;j++) { b[j][j]=1; a[j][j]+=ridge; }
    for(int j=0;j<d;j++) {
        const double r=1./a[j][j];
        a[j]=times(a[j],r); b[j]=times(b[j],r);
        for(int k=0;k<d;k++) if(k!=j) {
            double e=a[k][j];
            a[k]=diff(a[k],times(a[j],e));
            b[k]=diff(b[k],times(b[j],e));
        }
    }
    return b;
}

inline double ks(double* a,int n,double* b,int m) {
    sort(a,a+n); sort(b,b+m);
    int i=0,j=0;
    double best=0;
    while(i<n && j<m) {
        double x=min(a[i],b[j]);
        while(i<n && a[i]<=x) ++i;
        while(j<m && b[j]<=x) ++j;
        best=max(best,abs(double(i)/n-double(j)/m));
    }
    return best;
}

struct BayesRun {
    static constexpr int K=64;
    double mass[K+1]{1},base[K+1]{},scale[K+1]{};
    Moments runs[K+1]{};
    int count=0;
    BayesRun() {
        for(int r=0;r<=K;r++) {
            double a=1.5+r*.5;
            base[r]=lgamma(a+.5)-lgamma(a)-.5*log(2*acos(-1.)*(1+1./(1+r)));
            scale[r]=.5*(1+r)/(2+r);
        }
    }
    bool next(double x,double threshold) {
        double total=0;
        for(int r=min(K-1,count);r>=0;r--) {
            Moments z=runs[r];
            double mu=z.s/(1+r);
            double b=1.+.5*max(0.,z.q-z.s*mu);
            double logp=base[r]-.5*log(b)-(2.+r*.5)*log1p(scale[r]*sq(x-mu)/b);
            mass[r+1]=(mass[r]+(r==K-1?mass[K]:0.))*exp(logp);
            total+=mass[r+1];
            z.add(x);
            runs[r+1]=z;
        }
        count=min(count+1,K);
        constexpr double hazard=.005;
        mass[0]=hazard;
        double recent=0;
        for(int r=1;r<=count;r++) {
            mass[r]*=(1.-hazard)/max(1e-250,total);
            if(r<=5) recent+=mass[r];
        }
        return count>=12 && recent>threshold;
    }
};

struct Focus {
    struct Point { int t; double s; };
    vector<Point> hull[2];
    int t=0;
    double sum=0;
    void reset() {
        for(auto& h:hull) { h.clear(); h.push_back({0,0}); }
        t=0; sum=0;
    }
    double score(double x) {
        sum+=x; ++t;
        double best=0;
        for(int direction:{-1,1}) {
            auto& h=hull[direction>0];
            Point p={t,sum*direction};
            while(h.size()>=2) {
                auto a=h[h.size()-2],b=h.back();
                if((p.s-b.s)*(b.t-a.t)>(b.s-a.s)*(p.t-b.t)) break;
                h.pop_back();
            }
            for(auto a:h) if(p.s>a.s) best=max(best,sq(p.s-a.s)/(p.t-a.t));
            h.push_back(p);
        }
        return best;
    }
};

struct SDAR {
    double mean=0,variance=1,lag=0,prev=0;
    double loss(double x) {
        double e=x-mean,r=prev-mean;
        double phi=clamp(lag/(variance+1e-8),-.97,.97);
        double v=variance*(1.-sq(phi))+1e-6;
        double l=.5*(sq(e-phi*r)/v+log(v));
        prev=x;
        mean+=.04*e;
        variance=.96*variance+.04*sq(e);
        lag=.96*lag+.04*r*e;
        return l;
    }
};
struct QuantTree {
    int col[7]{};
    double cut[7]{};
    double prob[8]{};
    void train(const Vec* x,int d,mt19937_64& gen) {
        array<Vec,64> data;
        copy_n(x,64,data.begin());
        for(int k=0;k<7;k++) {
            int j=col[k]=int(gen()%d);
            auto it=data.begin()+8*k;
            nth_element(it,it+7,data.end(),[j](const Vec& l,const Vec& r){return l[j]<r[j];});
            cut[k]=(*(it+7))[j];
        }
        for(int i=0;i<64;i++) prob[bin(x[i])]+=1./64;
    }
    int bin(Vec x) const {
        for(int i=0;i<7;i++) if(x[col[i]]<=cut[i]) return i;
        return 7;
    }
};

struct RankBank {
    double reference[64]{},ties[64]{},log_capital[4]{},sum[2]{};
    int64_t n=0;
    void start(const double* x,mt19937_64& gen) {
        for(int i=0;i<64;i++) { reference[i]=x[i]; ties[i]=generate_canonical<double,53>(gen); }
        fill_n(log_capital,4,0.);
        n=65;
        sum[0]=sum[1]=0;
        for(int k=0;k<=64;k++) sum[1]+=abs(k/32.-1);
    }
    double log_step(double x,bool conformal,mt19937_64& gen) {
        double u=generate_canonical<double,53>(gen);
        if(conformal) {
            int greater=0,equal=1;
            const double b=abs(x);
            for(double value:reference) {
                greater+=abs(value)>b;
                equal+=abs(value)==b;
            }
            const double log_p=log((greater+(1.-u)*equal)/65.);
            for(int i=0;i<4;i++) {
                double lambda=.2*(i+1);
                log_capital[i]+=log(lambda)+(lambda-1.)*log_p;
            }
        } else {
            int rank=0;
            for(int i=0;i<64;i++) rank+=reference[i]<x || (reference[i]==x && ties[i]<u);
            double h[2]={rank/32.-1.,abs(rank/32.-1.)};
            for(int k=0;k<2;k++) {
                double bet=(h[k]-sum[k]/n)*(k?.85:.45);
                log_capital[2*k]+=log1p(bet);
                log_capital[2*k+1]+=log1p(-bet);
                sum[k]+=h[k];
            }
            ++n;
        }
        const double peak=*max_element(log_capital,log_capital+4);
        double total=0;
        for(double value:log_capital) total+=exp(value-peak);
        return peak+log(total*.25);
    }
};

struct Fourier {
    static constexpr int F=12;
    using Feature=array<double,F>;
    Feature freq{},phase{},fast{},slow{},sum{};
    struct Pivot { int t; Feature values; };
    array<Pivot,32> pivots{};
    int n=0;
    void start(mt19937_64& gen) {
        normal_distribution<double> normal;
        for(int i=0;i<F;i++) {
            freq[i]=normal(gen);
            phase[i]=generate_canonical<double,53>(gen)*6.28318530718;
        }
    }
    double update(double x,bool newma) {
        double score=0;
        ++n;
        for(int i=0;i<F;i++) {
            double p=cos(freq[i]*x+phase[i]);
            if(newma) {
                fast[i]+=(p-fast[i])*(n>1?.25:1.);
                slow[i]+=(p-slow[i])*(n>1?.03:1.);
                score+=sq(fast[i]-slow[i]);
            } else sum[i]+=p;
        }
        if(!newma) {
            for(int j=0;j<31 && (1<<j)<=n;j++) {
                auto& a=pivots[j];
                if(a.t && n-a.t>=4) {
                    double m=0;
                    for(int i=0;i<F;i++) m+=sq(sum[i]*a.t-n*a.values[i]);
                    score=max(score,m/(double(n)*a.t*(n-a.t)));
                }
                if(n%(1<<j)==0 && ((n>>j)&1)) a={n,sum};
            }
        }
        return score*2/F;
    }
};

struct ExpMMD {
    struct Bucket { int count; array<double,7> s; };
    array<Bucket,64> buckets{};
    int n=0;
    double update(double x) {
        Bucket b={1,{}};
        for(int j=0;j<7;j++) b.s[j]=exp(-.65*sq(x-j+3));
        buckets[n++]=b;
        int j=n-1;
        while(j>1 && buckets[j-2].count==buckets[j].count) {
            auto& prev=buckets[j-2];
            prev.count*=2;
            for(int k=0;k<7;k++) prev.s[k]+=buckets[j-1].s[k];
            for(int k=j;k<n;k++) buckets[k-1]=buckets[k];
            --n; j-=2;
        }
        int count=0;
        array<double,7> sums{},left{};
        for(int i=0;i<n;i++) {
            count+=buckets[i].count;
            for(int k=0;k<7;k++) sums[k]+=buckets[i].s[k];
        }
        double score=0;
        int a=0;
        for(int i=0;i<n-1;i++) {
            a+=buckets[i].count;
            double m=0;
            for(int k=0;k<7;k++) {
                left[k]+=buckets[i].s[k];
                m+=sq(left[k]*count-sums[k]*a);
            }
            if(a>=12 && count-a>=4) score=max(score,m/(double(count)*a*(count-a)));
        }
        return score;
    }
};

struct DensityFit {
    static constexpr int K=7;
    using Feature=array<double,K>;
    Feature theta{},delta{},last[32]{};
    array<Feature,K> gram{};
    int n=0;
    double update(double x,bool lsdd) {
        auto& outgoing=last[n%32];
        auto& middle=last[(n%32+16)%32];
        Feature fresh;
        for(int j=0;j<K;j++) {
            fresh[j]=exp(-sq(x-j+3));
            delta[j]+=(fresh[j]-2*middle[j]+outgoing[j])/16;
            if(!lsdd) for(int k=0;k<K;k++)
                gram[j][k]+=(middle[j]*middle[k]-outgoing[j]*outgoing[k])/16;
        }
        outgoing=fresh;
        if(++n<32) return 0;
        Feature next;
        double result=0;
        for(int j=0;j<K;j++) {
            double gradient=delta[j]-.04*theta[j];
            for(int k=0;k<K;k++) {
                double h=lsdd?1.253314137*exp(-.5*sq(j-k)):gram[j][k];
                gradient-=h*theta[k];
            }
            next[j]=theta[j]+(lsdd?.26:.55)*gradient;
            result+=next[j]*delta[j];
        }
        theta=next;
        return result;
    }
};

struct Anchors {
    struct Tail { Vec sum{}; int length=0; };
    Tail tail[3][8];
    double score(Vec x,int d) {
        double best=0;
        for(int k=0;k<d;k++) for(int j=0;j<8;j++) {
            const double b=(j%2?1.:-1.)*(.25*(1<<(j/2)));
            auto& w=tail[k][j];
            w.sum=diff(w.sum,times(x,-1)); ++w.length;
            double loglr=b*(w.sum[k]-.5*b*w.length);
            if(loglr<=0) w={};
            else best=max({best,loglr,(norm2(w.sum)-sq(w.sum[k]))/(2.*w.length)});
        }
        return best;
    }
};

struct DistanceTracker {
    double mu=0,var=0,last=0;
    int count=0;
    double step(double value,double rate) {
        double delta=value-mu;
        double score=delta/sqrt(var+1e-8);
        if(!count) mu=value;
        else {
            mu+=rate*delta;
            var=(1-rate)*(var+rate*sq(delta));
        }
        last=value;
        ++count;
        return count>=6?score:0;
    }
};

struct Control {
    int id, d, age=0;
    double mult,offset=0,sd=1,pos=0,neg=0,smoother=0,second=0;
    array<double,8> weights{},cell{};
    QuantTree qt;
    RankBank bank;
    BayesRun bayes;
    SDAR ar1,ar2;
    Anchors anchor;
    Focus focus;
    Fourier kernel;
    ExpMMD exponential;
    DensityFit density;
    int width=0;
    mt19937_64 &rng;
    Control(int method,int dim,double factor,mt19937_64& generator)
        :id(method),d(dim),mult(factor),rng(generator) {
        if(id==178) focus.reset();
        if(id==182 || id==184) kernel.start(rng);
    }
    bool restart(const double* x,const Vec* w) {
        if(id==206) return false;
        age=0; pos=neg=smoother=second=0;
        if(id==178) focus.reset();
        if(id==179) anchor={};
        if(id==181) { qt={}; qt.train(w,d,rng); copy_n(qt.prob,8,cell.begin()); return true; }
        if(id==199) weights.fill(0);
        if(id==200 || id==204) { bank.start(x,rng); return true; }
        if(id==169) bayes=BayesRun{};
        if(id==183) exponential={};
        if(id==184) { kernel.n=0; kernel.sum={}; kernel.pivots={}; }
        if((id>=171 && id<=175) || id==178 || id==195 || id==199) {
            Moments z;
            for(int i=48;i<64;i++) z.add(x[i]);
            offset=z.mu(); sd=sqrt(max(z.var(),.06));
            return true;
        }
        return false;
    }
    bool next(const double* x,const Vec* w,int t) {
        ++age;
        double v=x[63],z=(v-offset)/sd;
        switch(id) {
        case 169: return bayes.next(v,.58*mult);
        case 171: return abs(z)>3.75*mult;
        case 172:
            pos=max(0.,pos+z-.5);
            neg=max(0.,neg-z-.5);
            return max(pos,neg)>6.25*mult;
        case 173:
            smoother+=.2*(z-smoother);
            return abs(smoother)>1.24*mult;
        case 174:
            pos=min(1e80,(1+pos)*exp(z-.5));
            neg=min(1e80,(1+neg)*exp(-z-.5));
            return max(pos,neg)>exp(7.5*mult);
        case 175: {
            if(age<8) return false;
            double s=accumulate(x+56,x+64,0.);
            return abs(s-8*offset)>10*mult*sd;
        }
        case 176: {
            width=min(64,width+1);
            if(width<16) return false;
            Moments all;
            for(int i=64-width;i<64;i++) all.add(.5+.5*x[i]/(1+abs(x[i])));
            double delta=log(2*log(width)/.01)*sq(min(mult,1.10));
            double suffix=0;
            for(int k=1;k<=width-6;k++) {
                double y=x[64-k];
                suffix+=.5+.5*y/(1+abs(y));
                if(k<6) continue;
                double m=1./k+1./(width-k);
                double cutoff=sqrt(2*all.var()*delta*m)+2*delta*m/3;
                if(abs(suffix/k-(all.s-suffix)/(width-k))>cutoff) {
                    width=k;
                    return true;
                }
            }
            return false;
        }
        case 177: {
            if(t%2) return false;
            double ref[48],block[16];
            copy_n(x,48,ref); copy_n(x+48,16,block);
            for(int k=0;k<16;k++) swap(ref[k],ref[k+rng()%(48-k)]);
            return ks(ref,16,block,16)>.655*mult;
        }
        case 178: return focus.score(z)>sq(3.9*mult);
        case 179: return anchor.score(w[63],d)>10*mult;
        case 180: {
            double s=0;
            for(int j=0;j<d;j++) {
                double h=0,lo=0,hi=0,ref=0,variance=0;
                for(int i=0;i<32;i++) ref+=w[i][j]/32;
                for(int i=0;i<32;i++) for(int lag=0;lag<=min(i,3);lag++)
                    variance+=(lag?2*(1-lag/4.):1.)*(w[i][j]-ref)*(w[i-lag][j]-ref)/32;
                for(int i=32;i<64;i++) {
                    h+=w[i][j]-ref;
                    double a=h/(i+1);
                    lo=min(lo,a); hi=max(hi,a);
                }
                s=max(s,(hi-lo)*sqrt(32/max(.2,variance)));
            }
            return s>3.1*mult;
        }
        case 181: {
            int k=qt.bin(w[63]);
            double s=0;
            for(int i=0;i<8;i++) {
                cell[i]+=.15*((i==k)-cell[i]);
                s+=sq(cell[i]-qt.prob[i])/(qt.prob[i]+.01);
            }
            return s>2.65*mult;
        }
        case 182: return kernel.update(v,true)>.365*mult;
        case 183: return exponential.update(v)>5.35*mult;
        case 184: return kernel.update(v,false)>4.95*mult;
        case 188: return density.update(v,false)>.89*mult;
        case 189: return density.update(v,true)>.20*mult;
        case 195: {
            double score=.5*sq(z)-1;
            pos=max(0.,pos+score-(sq(z)/32-.25));
            neg=max(0.,neg+.25*(score-(8*sq(z)-4)));
            return max(pos,neg)>6*mult;
        }
        case 199: {
            double total=0;
            for(int i=0;i<8;i++) {
                double b=(i%2?1.:-1.)*(.25*(1<<(i/2)));
                weights[i]=min(1e80,(1+weights[i])*exp(b*z-.5*sq(b)));
                total+=weights[i];
            }
            return total>8*exp(7.6*mult);
        }
        case 200: case 204: return bank.log_step(v,id==200,rng)>4.5*mult;
        case 206: {
            double loss=ar1.loss(v);
            smoother+=.4*(loss-smoother);
            second+=.4*(ar2.loss(smoother)-second);
            return second>4.5*mult;
        }
        }
        return false;
    }
};

inline double sig_mmd(const double* x) {
    array<double,7> delta{};
    for(int k=0;k<8;k++) {
        const double* z=x+8*k;
        double a=0,b=0,ab=0,ba=0,triple=0;
        for(int i=1;i<8;i++) {
            double u=1./7,v=tanh(z[i])-tanh(z[i-1]);
            triple+=ab*v+.5*a*v*v+u*v*v/6;
            ab+=a*v+u*v/2;
            ba+=b*u+v*u/2;
            a+=u; b+=v;
        }
        array<double,7> s={b,.5*b*b,ab,ba,triple,b*b*b/6,tanh(z[0])};
        for(int j=0;j<7;j++) delta[j]+=(k<5?-.2:1./3)*s[j];
    }
    return inner_product(delta.begin(),delta.end(),delta.begin(),0.);
}

inline double rbf(double x,double y) { return exp(-.5*sq(x-y)); }
inline double scan_b(const double* x,int m,int count) {
    double sum=0;
    for(int i=0;i<m;i++) for(int j=0;j<i;j++) {
        double a=x[64-m+i],b=x[64-m+j];
        sum+=count*rbf(a,b);
        for(int k=0;k<count;k++) {
            double c=x[k*m+i],d=x[k*m+j];
            sum+=rbf(c,d)-rbf(a,d)-rbf(b,c);
        }
    }
    return 2*sum/(count*m*(m-1));
}

inline double temporal_hsic(const double* x) {
    static const auto centered=[] {
        array<array<double,32>,32> k{};
        double mu[32]{},avg=0;
        for(int i=0;i<32;i++) for(int j=0;j<32;j++) {
            k[i][j]=exp(-sq(i-j)/128.);
            mu[i]+=k[i][j]/32; avg+=k[i][j]/1024;
        }
        for(int i=0;i<32;i++) for(int j=0;j<32;j++) k[i][j]+=avg-mu[i]-mu[j];
        return k;
    }();
    double s=0;
    for(int i=0;i<32;i++) {
        s+=centered[i][i];
        for(int j=0;j<i;j++) s+=2*centered[i][j]*rbf(x[i],x[j]);
    }
    return s/32;
}

inline double histogram_distance(const double* x) {
    int a[8]{},b[8]{};
    for(int i=0;i<64;i++) {
        int k=clamp(int(4+1.6*x[i]),0,7);
        (i<32?a:b)[k]++;
    }
    double v=0;
    for(int k=0;k<8;k++) v+=sq(sqrt(a[k])-sqrt(b[k]));
    return sqrt(v/64);
}

struct Neighbors {
    int count=0;
    array<array<int,4>,48> graph{};
    array<double,48> weight{};
    Neighbors(const double* x,int length,int size,int num,bool directional=false):count(size) {
        double norm[48][8]{};
        for(int i=0;i<size;i++) {
            const double *y=x+64-size-length+1+i;
            Moments a;
            for(int j=0;j<length;j++) a.add(y[j]);
            for(int j=0;j<length;j++) norm[i][j]=length==1?y[j]:(y[j]-a.mu())/sqrt(a.var()+1e-8);
        }
        for(int i=0;i<size;i++) {
            double best[4]={1e100,1e100,1e100,1e100};
            fill_n(graph[i].begin(),4,-1);
            for(int j=0;j<(directional?i:size);j++) {
                if(abs(i-j)<length) continue;
                double z=0;
                for(int h=0;h<length;h++) z+=sq(norm[i][h]-norm[j][h]);
                if(z>=best[num-1]) continue;
                int h=num-1;
                while(h>0 && z<best[h-1]) {
                    best[h]=best[h-1];graph[i][h]=graph[i][h-1];--h;
                }
                best[h]=z;graph[i][h]=j;
            }
            weight[i]=1/(1+sqrt(best[0]));
        }
    }
    double crossing(int k) const {
        int total=0;
        for(int i=0;i<count;i++) for(int j:graph[i]) if(j>=0) total+=(i<k)!=(j<k);
        return total;
    }
    double balanced(int k,bool f1) const {
        int a=0,b=0;
        for(int i=0;i<count;i++) {
            int votes=0;
            for(int j:graph[i]) votes+=j>=k;
            if(i<k) a+=votes<2; else b+=votes>=2;
        }
        if(!f1) return .5*(double(a)/k+double(b)/(count-k));
        return double(a)/(a+count-b)+double(b)/(b+count-a);
    }
    double density(uint64_t mask) const {
        double loss=0;
        for(int i=0;i<count;i++) {
            int n=0;
            for(int j:graph[i]) n+=int((mask>>j)&1);
            loss+=abs(n-2);
        }
        return loss/count;
    }
};
inline double binary_entropy(double p) {
    return p<=0 || p>=1 ? 0 : -p*log(p)-(1-p)*log(1-p);
}
inline double categorical_entropy(const double* x,int n) {
    int bins[4]{};
    for(int i=0;i<n;i++) ++bins[(x[i]>-.7)+(x[i]>0)+(x[i]>.7)];
    double s=0;
    for(int b:bins) if(b) s+=b*log(double(n)/b);
    return s;
}
inline double arc_cut(const double* x,bool entropy) {
    constexpr int exclusion=5;
    const Neighbors graph(x,exclusion,40,1,true);
    static const auto optional_flow=[](){
        array<double,40> expected{};
        for(int i=14;i<40-2*exclusion;i++)
            for(int k=i+exclusion+1;k<40;k++) expected[i]+=(i+1.)/(k-exclusion+1.);
        return expected;
    }();
    double c[41]{};
    for(int i=0;i<40;i++) {
        int j=graph.graph[i][0];
        if(j<0) continue;
        double u=1;
        if(entropy) {
            u=graph.weight[i]/(i-j);
            int next=graph.graph[j][0];
            if(next>=0) { c[next]+=u*.5; c[i]-=u*.5; }
        }
        c[j]+=u; c[i]-=u;
    }
    double score=0,flow=0;
    for(int i=0;i<40;i++) {
        flow+=c[i];
        if(i<14 || i>34) continue;
        double q=flow/((i+1.)*(39-i)/40);
        if(entropy) {
            double gain=categorical_entropy(x+24,40)-categorical_entropy(x+24,i+1)
                          -categorical_entropy(x+25+i,39-i);
            score=max(score,gain/(1.+12*q));
        } else if(optional_flow[i]>0) score=max(score,1-(flow-exclusion)/optional_flow[i]);
    }
    return score;
}

inline double split_logit(const double* x,int k) {
    Vec w{};
    auto feature=[](double z) { return Vec{1.,tanh(z),tanh(abs(z)-.7)}; };
    for(int iter=0;iter<5;iter++) {
        Vec grad{};
        Mat h{};
        for(int i=0;i<32;i++) {
            Vec u=feature(x[i]);
            double r=1./(1+exp(-dot(w,u))),s=r*(1-r);
            grad=diff(grad,times(u,r-(i>=k)));
            for(int j=0;j<3;j++) for(int l=0;l<3;l++) h[j][l]+=s*u[j]*u[l];
        }
        w=diff(w,mul(inverse(h,3,.6),diff(times(w,.6),grad)));
    }
    double score=32*binary_entropy(k/32.);
    for(int i=0;i<32;i++) score-=log1p(exp((i<k?1.:-1.)*dot(w,feature(x[i]))));
    return score;
}
inline double nn_score(const double* x,mt19937_64& rng) {
    double a[6],b[6],v[6]{};
    for(int j=0;j<6;j++) {
        a[j]=generate_canonical<double,53>(rng)*3-1.5;
        b[j]=generate_canonical<double,53>(rng)*2-1;
    }
    double bias=0;
    auto model=[&](double z,double target,bool train) {
        double h[6],s=bias;
        for(int j=0;j<6;j++) { h[j]=tanh(a[j]*z+b[j]); s+=v[j]*h[j]; }
        if(train) {
            double e=.15*(target-1/(1+exp(-s)));
            bias+=e;
            for(int j=0;j<6;j++) {
                double d=e*v[j]*(1-h[j]*h[j]);
                a[j]+=d*z; b[j]+=d; v[j]+=e*h[j];
            }
        }
        return s;
    };
    for(int it=0;it<4;it++) for(int i=0;i<12;i++) {
        model(x[i],0,true); model(x[48+i],1,true);
    }
    double s=0;
    for(int i=0;i<4;i++) s+=model(x[60+i],1,false)-model(x[12+i],0,false);
    return s*.25;
}

inline Vec laplacian_stats(const double* x) {
    Vec f{};
    for(double r:{.35,.8,1.5}) {
        int parent[8],degree[8]{};
        iota(parent,parent+8,0);
        auto root=[&](int i) {while(i!=parent[i]) i=parent[i];return i;};
        int components=8;
        for(int i=1;i<8;i++) for(int j=0;j<i;j++) {
            if(sq(x[i]-x[j])+sq(x[i+1]-x[j+1])>r*r) continue;
            ++degree[i]; ++degree[j];
            int a=root(i),b=root(j);
            if(a!=b) { parent[b]=a; --components; }
        }
        f[0]+=components;
        for(int n:degree) { f[1]+=n; f[2]+=n*(n+1); }
    }
    return {f[0]/24,f[1]/168,f[2]/1344};
}

struct Geometric {
    Vec mean{};
    Mat scale{};
    double accum=0;
    void fit(const double* x) {
        Vec f[28];
        for(int i=0;i<28;i++) f[i]=laplacian_stats(x+2*i);
        scale=inverse(cov(f,28,3,&mean),3,.0005);
    }
    double step(const double* x) {
        Vec z=diff(laplacian_stats(x+55),mean);
        accum=max(0.,accum+sqrt(dot(z,mul(scale,z)))-1.9);
        return accum;
    }
};

inline double acf_manifold_glr(const Vec* x,int d) {
    struct Leaf { Vec origin,dir; };
    Leaf leaves[3];
    for(int i=0;i<3;i++) {
        int n=i?16:32;
        Mat m=cov(x+(i==2?16:0),n,d,&leaves[i].origin);
        leaves[i].dir=principal(m);
    }
    auto residual=[&](Vec z){
        double loss=1e50;
        for(int i=0;i<3;i++) {
            Vec u=diff(z,leaves[i].origin);
            loss=min(loss,norm2(u)-.95*sq(dot(leaves[i].dir,u))+(i?.025:0));
        }
        return sqrt(max(0.,loss));
    };
    Moments reference;
    for(int i=32;i<48;i++) reference.add(residual(x[i]));
    double best=0,s=0;
    for(int j=1;j<=16;j++) {
        s+=residual(x[64-j])-reference.mu();
        best=max(best,s/sqrt(j*(reference.var()+.015)));
    }
    return best;
}
inline double fisher_trace(const Vec* w,int d) {
    Mat a=cov(w,32,d),b=cov(w+32,32,d);
    Mat ai=inverse(a,d,.05),bi=inverse(b,d,.05);
    double s=0;
    for(int i=0;i<d;i++) {
        a[i][i]+=.05; b[i][i]+=.05;
        s+=dot(ai[i],b[i])+dot(bi[i],a[i])-2;
    }
    return s;
}
inline double confidence_gap(const double* x,double mult) {
    Cumulative c(x);
    auto radius=[&](double n){return mult*sqrt((n+1)*log(400*(n+1)))/n;};
    double lower[61],upper[61],l=-1e20,h=1e20,gap=-1e20;
    for(int n=5;n<=60;n++) {
        double y=c(0,n).mu(),d=radius(n);
        lower[n]=l=max(l,y-d);
        upper[n]=h=min(h,y+d);
    }
    l=-1e20; h=1e20;
    for(int n=4;n<=59;n++) {
        double y=c(64-n,64).mu(),d=radius(n);
        l=max(l,y-d); h=min(h,y+d);
        gap=max(gap,max(l,lower[64-n])-min(h,upper[64-n]));
    }
    return gap;
}

inline double kdq_kl(const Vec* x,int d,int left=0,int right=64) {
    array<int,64> idx;
    iota(idx.begin(),idx.end(),0);
    auto visit=[&](auto&& self,int a,int b,int depth)->double {
        int n=0;
        for(int i=a;i<b;i++) n+=idx[i]<32;
        int m=b-a-n;
        if(depth<4 && n>=4) {
            int k=depth%d;
            double lo=1e30,hi=-1e30;
            for(int i=a;i<b;i++) if(idx[i]<32) {
                lo=min(lo,x[idx[i]][k]); hi=max(hi,x[idx[i]][k]);
            }
            if(hi>lo) {
                int pos=int(partition(idx.begin()+a,idx.begin()+b,[&](int i){
                    return x[i][k]<(lo+hi)*.5;
                })-idx.begin());
                if(pos>a && pos<b) return self(self,a,pos,depth+1)+self(self,pos,b,depth+1);
            }
        }
        return (n-m)*log((n+.5)/(m+.5));
    };
    return visit(visit,left,right,0);
}

inline double polya(const double* x) {
    static const auto logGamma=[] {
        array<array<double,100>,5> table{};
        for(int j=0;j<5;j++) for(int i=0;i<100;i++)
            table[j][i]=lgamma(.5+j*j+i);
        return table;
    }();
    static constexpr double edges[]={-1.53412,-1.15035,-.88715,-.67449,-.48878,-.31864,
                                    -.15731,0,.15731,.31864,.48878,.67449,.88715,1.15035,1.53412};
    int a[32]{},b[32]{};
    for(int i=0;i<64;i++) {
        int k=16+int(lower_bound(edges,edges+15,x[i])-edges);
        ++(i<32?a:b)[k];
    }
    double v=0;
    for(int i=15;i>0;i--) {
        a[i]=a[2*i]+a[2*i+1]; b[i]=b[2*i]+b[2*i+1];
        if(!a[i] || !b[i]) continue;
        int depth=bit_width(unsigned(i))-1;
        const auto& g=logGamma[depth];
        auto beta=[&](int l,int r){
            double s=.5+depth*depth;
            return g[l]+g[r]-2*g[0]-lgamma(2*s+l+r)+lgamma(2*s);
        };
        v+=beta(a[2*i],a[2*i+1])+beta(b[2*i],b[2*i+1])
           -beta(a[2*i]+b[2*i],a[2*i+1]+b[2*i+1]);
    }
    return v;
}

inline double clustered_ad(const Vec* x,int d) {
    Vec mu;
    Mat m=cov(x,32,d,&mu);
    double best=0;
    double left=0,right=0,z[64];
    bool cluster[64]{};
    for(int component=0;component<min(d,2);component++) {
        Vec v=principal(m);
        Vec mv=mul(m,v);
        double lambda=dot(v,mv);
        if(lambda<1e-8) break;
        for(int j=0;j<d;j++) for(int k=0;k<d;k++)
            m[j][k]-=mv[j]*v[k]+v[j]*mv[k]-lambda*v[j]*v[k];
        for(int i=0;i<64;i++) z[i]=dot(diff(x[i],mu),v);
        if(!component) {
            left=-sqrt(lambda); right=sqrt(lambda);
            for(int iter=0;iter<5;iter++) {
                Moments l,r;
                for(int i=0;i<32;i++) (z[i]<(left+right)/2?l:r).add(z[i]);
                if(!l.n || !r.n) break;
                left=l.mu(); right=r.mu();
            }
            for(int i=0;i<64;i++) cluster[i]=z[i]<(left+right)/2;
        }
        for(int c=0;c<2;c++) {
            pair<double,bool> sorted[64]; int n=0,k=0;
            for(int i=0;i<64;i++) if(cluster[i]==c) {
                sorted[n++]={z[i],i<32}; k+=i<32;
            }
            if(k<3 || n-k<3) continue;
            sort(sorted,sorted+n);
            double stat=0;
            int first=0,start=0;
            for(int i=1;i<n;i++) {
                first+=sorted[i-1].second;
                if(sorted[i].first!=sorted[i-1].first) {
                    stat+=(i-start)*sq(n*first-i*k)/double(i*(n-i));
                    start=i;
                }
            }
            best=max(best,stat/(k*(n-k)));
        }
    }
    return best;
}
inline double lda_auc(const double* x) {
    double auc=0;
    for(int fold=0;fold<2;fold++) {
        double left=0,right=0;
        for(int j=1-fold;j<32;j+=2) {left+=x[j];right+=x[32+j];}
        for(int j=fold;j<32;j+=2) for(int k=32+fold;k<64;k+=2) {
            double diff=(right-left)*(x[k]-x[j]);
            auc+=diff>0?1:diff==0?.5:0;
        }
    }
    return auc/512;
}
inline double ensemble_ks(const Vec* w,int d,mt19937_64& rng) {
    double scores[3];
    for(int j=0;j<d;j++) {
        Seq buf;
        for(int i=0;i<64;i++) buf[i]=w[i][j];
        scores[j]=ks(buf.data(),32,buf.data()+32,32);
    }
    double best=0;
    for(int i=0;i<4;i++) {
        int mask=1+int(rng()%((1<<d)-1)),n=0;
        double v[3];
        for(int j=0;j<d;j++) if((mask>>j)&1) v[n++]=scores[j];
        if(n>1 && v[0]>v[1]) swap(v[0],v[1]);
        if(n==3) {
            if(v[1]>v[2]) swap(v[1],v[2]);
            if(v[0]>v[1]) swap(v[0],v[1]);
        }
        best=max(best,v[(n-1)/2]);
    }
    return best;
}
inline double permuted_drift(const double* x,int id,mt19937_64& rng) {
    Moments null;
    double observed=0;
    if(id==212) {
        double a[32];
        copy_n(x,32,a);
        for(int j=0;j<32;j++) observed+=sq(x[j]-x[j+32]);
        for(int k=0;k<16;k++) {
            shuffle(a,a+32,rng);
            double cost=0;
            for(int i=0;i<32;i++) cost+=sq(x[i]-a[i]);
            null.add(cost);
        }
    } else {
        if(all_of(x+33,x+64,[&](double v){return v==x[32];})) return 0;
        Neighbors g(x,1,32,4);
        observed=g.density(65535);
        int a[32];
        iota(a,a+32,0);
        for(int k=0;k<16;k++) {
            shuffle(a,a+32,rng);
            uint64_t mask=0;
            for(int j=0;j<16;j++) mask|=1ULL<<a[j];
            null.add(g.density(mask));
        }
    }
    return (id==212?abs(observed-null.mu()):observed-null.mu())/sqrt(null.var()+1e-8);
}

inline double one_class(const double* x) {
    constexpr int n=32;
    constexpr double cap=.25;
    double kernel[n][n],alpha[n],grad[n]{};
    for(int i=0;i<n;i++) {
        alpha[i]=1./n;
        for(int j=0;j<=i;j++) kernel[i][j]=kernel[j][i]=rbf(x[i],x[j]);
    }
    for(int i=0;i<n;i++) for(int j=0;j<n;j++) grad[i]+=kernel[i][j]*alpha[j];
    for(int it=0;it<56;it++) {
        int hi=-1,lo=-1;
        for(int i=0;i<n;i++) {
            if(alpha[i]>1e-9 && (hi<0 || grad[hi]<grad[i])) hi=i;
            if(alpha[i]<cap-1e-9 && (lo<0 || grad[lo]>grad[i])) lo=i;
        }
        if(hi<0 || lo<0 || grad[hi]-grad[lo]<1e-6) break;
        double step=min({alpha[hi],cap-alpha[lo],(grad[hi]-grad[lo])/(2.-2*kernel[hi][lo]+1e-12)});
        alpha[hi]-=step; alpha[lo]+=step;
        for(int i=0;i<n;i++) grad[i]+=step*(kernel[i][lo]-kernel[i][hi]);
    }
    double rho=1;
    for(int j=0;j<n;j++) if(alpha[j]<cap-1e-9) rho=min(rho,grad[j]);
    int out=0;
    for(int i=48;i<64;i++) {
        double f=0;
        for(int j=0;j<n;j++) if(alpha[j]>1e-9) f+=alpha[j]*rbf(x[i],x[j]);
        out+=f+1e-3<rho;
    }
    return out/16.;
}

inline double mixture_ll(const double* x) {
    Moments z;
    for(int i=0;i<40;i++) z.add(x[i]);
    double variance=max(.05,z.var());
    double mu[2]={z.mu()-sqrt(variance),z.mu()+sqrt(variance)};
    double weight=.5;
    for(int it=0;it<5;it++) {
        double a=0,b=0,c=0;
        for(int i=0;i<40;i++) {
            double w=1/(1+exp(clamp((sq(x[i]-mu[0])-sq(x[i]-mu[1]))/(2*variance),-40.,40.))*(1-weight)/weight);
            a+=w; b+=w*x[i]; c+=(1-w)*x[i];
        }
        mu[0]=b/max(1e-8,a); mu[1]=c/max(1e-8,40-a);
        weight=clamp(a/40,.02,.98);
        variance=max(.01,(z.q-a*sq(mu[0])-(40-a)*sq(mu[1]))/40);
    }
    auto loss=[&](double v){
        double a=-.5*sq(v-mu[0])/variance,b=-.5*sq(v-mu[1])/variance,t=max(a,b);
        return -(t+log(weight*exp(a-t)+(1-weight)*exp(b-t)));
    };
    Moments reference;
    for(int i=0;i<40;i++) reference.add(loss(x[i]));
    double total=0;
    for(int i=40;i<64;i++) total+=loss(x[i]);
    return (total-24*reference.mu())/sqrt(24*(reference.var()+.03));
}

inline double boundary_drift(const double* x) {
    constexpr int width=6, n=32-width+1;
    using Lag=array<double,width>;
    auto distance=[](const Lag& a,const Lag& b) {
        double s=0;
        for(int h=0;h<width;h++) s+=sq(a[h]-b[h]);
        return s;
    };
    Lag point[2*n],center[2]{};
    int label[2*n]{};
    for(int i=0;i<2*n;i++) {
        copy_n(x+32*(i/n)+i%n,width,point[i].begin());
        for(int h=0;h<width;h++) center[1][h]+=point[i][h]/(2*n);
    }
    for(int k=0;k<2;k++) {
        double far=-1;
        for(const auto& y:point) {
            double d=distance(y,center[1-k]);
            if(d>far) { far=d; center[k]=y; }
        }
    }
    for(int pass=0;pass<6;pass++) {
        Lag sum[2]{};
        int size[2]{};
        bool changed=false;
        for(int i=0;i<2*n;i++) {
            int k=distance(point[i],center[1])<distance(point[i],center[0]);
            changed|=k!=label[i];
            label[i]=k;
            ++size[k];
            for(int h=0;h<width;h++) sum[k][h]+=point[i][h];
        }
        if(!size[0] || !size[1]) return 1;
        if(!changed) break;
        for(int k=0;k<2;k++) for(int h=0;h<width;h++) center[k][h]=sum[k][h]/size[k];
    }
    double best=1;
    for(int side=0;side<2;side++) {
        int count[2]{};
        for(int sample=0;sample<2;sample++) {
            uint32_t used=0;
            for(int i=0;i<n;i++) if(label[i]==side) {
                int k=-1; double nearest=1e50;
                for(int j=0;j<n;j++) {
                    int row=sample*n+j;
                    if(label[row]==side) continue;
                    double d=distance(point[i],point[row]);
                    if(d<nearest) {nearest=d; k=j;}
                }
                if(k>=0) used|=uint32_t(1)<<k;
            }
            count[sample]=1+popcount(used);
        }
        int trials=count[0]+count[1]-1;
        double pdf=ldexp(1.,-trials),cdf=pdf;
        for(int k=1;k<min(count[0],count[1]);k++) {
            pdf*=double(trials+1-k)/k;
            cdf+=pdf;
        }
        best=min(best,2*cdf);
    }
    return best;
}

inline double assignment(const Vec* x,int n,const Vec* y,int m) {
    int link[33]{},way[33]{};
    double left[33]{},right[33]{},dist[33][33];
    for(int i=1;i<=n;i++) for(int j=1;j<=n;j++)
        dist[i][j]=sqrt(norm2(diff(x[i-1],y[(j-1)%m])));
    for(int i=1;i<=n;i++) {
        double costs[33];
        fill_n(costs,n+1,1e50);
        bool seen[33]{};
        link[0]=i;
        int j=0;
        do {
            seen[j]=true;
            int row=link[j],next=0;
            double minimum=1e100;
            for(int k=1;k<=n;k++) if(!seen[k]) {
                double v=dist[row][k]-left[row]-right[k];
                if(v<costs[k]) {costs[k]=v;way[k]=j;}
                if(costs[k]<minimum) {minimum=costs[k];next=k;}
            }
            for(int k=0;k<=n;k++) {
                if(seen[k]) {left[link[k]]+=minimum; right[k]-=minimum;}
                else costs[k]-=minimum;
            }
            j=next;
        } while(link[j]);
        do {
            int k=way[j];
            link[j]=link[k]; j=k;
        } while(j);
    }
    return -right[0]/n;
}

struct Watch {
    Vec buf[16]{};
    int size=0;
    bool step(const Vec* y,double factor) {
        if(size>=16) {
            double ref=0;
            for(int i=0;i<16;i+=4) ref=max(ref,assignment(buf,16,buf+i,4));
            if(assignment(buf,16,y,4)>1.65*factor*ref+1e-6) {
                size=0; return true;
            }
            move(buf+4,buf+16,buf);
            size-=4;
        }
        copy_n(y,4,buf+size);size+=4;
        return false;
    }
};

struct Sliced {
    array<Vec,6> axes{};
    double history[32]{};
    int n=0;
    void start(int d,mt19937_64& rng) {
        normal_distribution<double> gauss;
        for(auto& u:axes) {
            for(int i=0;i<d;i++) u[i]=gauss(rng);
            u=unit(u);
        }
    }
    bool step(const Vec* w,double factor) {
        double score=0;
        for(auto v:axes) {
            double x[32];
            for(int i=0;i<32;i++) x[i]=dot(v,w[32+i]);
            sort(x,x+16);sort(x+16,x+32);
            for(int i=0;i<16;i++) score+=sq(x[i]-x[16+i]);
        }
        score=sqrt(score/96);
        double threshold=1e8;
        if(n>=8) {
            int terms=min(n,32),q=int(.95*(terms-1));
            double values[32];
            copy_n(history,terms,values);
            nth_element(values,values+q,values+terms);
            threshold=values[q]*1.6*factor;
        }
        history[(n++)%32]=score;
        return score>threshold+1e-6;
    }
};

inline double binary_split(const Cumulative& z,int n) {
    double best=0;
    for(int k=4;k<=n-4;k++) best=max(best,z.gain(0,k,n));
    return best;
}
inline bool pelt(const Cumulative& z,int n,double penalty) {
    double cost[65];
    int active[65]={0},m=1;
    cost[0]=-penalty;
    for(int t=1;t<=n;t++) {
        double best=1e100,tmp[65];
        for(int i=0;i<m;i++) {
            tmp[i]=cost[active[i]]+z(active[i],t).sse();
            best=min(best,tmp[i]+penalty);
        }
        cost[t]=best;
        int j=0;
        for(int i=0;i<m;i++) if(tmp[i]<best) active[j++]=active[i];
        active[j++]=t;
        m=j;
    }
    return cost[n]+1e-8<z(0,n).sse();
}
inline bool bottom_up(const Cumulative& z,int n,double penalty) {
    int b[33],m=n/2;
    for(int i=0;i<m;i++) b[i]=2*i;
    b[m]=n;
    while(m>1) {
        double cost=1e100;
        int candidate=1;
        for(int i=1;i<m;i++) {
            double gain=z.gain(b[i-1],b[i],b[i+1]);
            if(gain<cost) {cost=gain; candidate=i;}
        }
        if(cost>penalty) return true;
        for(int i=candidate;i<m;i++) b[i]=b[i+1];
        --m;
    }
    return false;
}
inline double greedy_gaussian(const Cumulative& z,int n) {
    auto penalized=[](Moments a) {
        double v=(a.sse()+.8)/a.n;
        return a.n*log(v)-.8/v;
    };
    double cost=penalized(z(0,n)),best=0;
    for(int k=5;k<=n-5;k++) best=max(best,cost-penalized(z(0,k))-penalized(z(k,n)));
    return best;
}
inline double energy(const double* x,int n) {
    double left=0,right=0,cross=0,all[64]{},prior[64]{};
    for(int j=0;j<n;j++) for(int i=0;i<j;i++) {
        double dist=abs(x[i]-x[j]);
        right+=dist;
        prior[j]+=dist; all[i]+=dist; all[j]+=dist;
    }
    double best=0;
    for(int i=0;i<n-1;i++) {
        cross+=all[i]-2*prior[i];
        left+=prior[i];right-=all[i]-prior[i];
        int a=i+1,b=n-a;
        if(a>=5 && b>=5) best=max(best,(cross-left*b/(a-1)-right*a/(b-1))*2/n);
    }
    return best;
}
inline double information_gain(const Vec* w,int n,int d) {
    Vec right{},left{};
    for(int i=0;i<n;i++) for(int j=0;j<d;j++) right[j]+=abs(w[i][j])+.001;
    auto entropy=[d](Vec u){
        double s=u[0]+u[1]+u[2],r=0;
        for(int j=0;j<d;j++) r+=u[j]*log(s/u[j]);
        return r;
    };
    double base=entropy(right),best=0;
    for(int i=0;i<n-4;i++) {
        for(int j=0;j<d;j++) {
            double mass=abs(w[i][j])+.001;
            right[j]-=mass; left[j]+=mass;
        }
        if(i>=3) best=max(best,base-entropy(left)-entropy(right));
    }
    return best;
}

struct Tire {
    using Window=array<double,8>;
    using Latent=array<double,4>;
    struct Autoencoder {
        Window weights[4]{};
        static Window input(const double* x,bool frequency) {
            Window z;
            if(!frequency) {
                for(int j=0;j<8;j++) z[j]=tanh(.5*x[j]);
                return z;
            }
            constexpr double a=.7071067811865476;
            constexpr double c[]={1,a,0,-a,-1,-a,0,a};
            for(int j=0;j<8;j++) {
                double re=0,im=0;
                for(int i=0;i<8;i++) {re+=x[i]*c[(i*j)%8];im+=x[i]*c[(i*j+2)%8];}
                z[j]=tanh(sqrt(sq(re)+sq(im))*.25);
            }
            return z;
        }
        Latent encode(const Window& z) const {
            Latent h;
            for(int i=0;i<4;i++) h[i]=tanh(inner_product(z.begin(),z.end(),weights[i].begin(),0.));
            return h;
        }
        void train(const double* x,bool frequency,mt19937_64& rng) {
            normal_distribution<double> gauss(0.,.3);
            for(auto& row:weights) for(double& v:row) v=gauss(rng);
            for(int k=0;k<8;k++) {
                Latent prev{};
                for(int i=0;i<=56;i++) {
                    Window z=input(x+i,frequency);
                    Latent h=encode(z);
                    Window r=z;
                    for(int j=0;j<8;j++) for(int a=0;a<4;a++) r[j]-=weights[a][j]*h[a];
                    for(int a=0;a<4;a++) {
                        double grad=inner_product(r.begin(),r.end(),weights[a].begin(),0.);
                        if(i && a<2) grad-=.5*(h[a]-prev[a]);
                        for(int j=0;j<8;j++) weights[a][j]+=.035*(r[j]*h[a]+grad*(1-sq(h[a]))*z[j]);
                    }
                    prev=h;
                }
            }
        }
        double score(const double* x,bool frequency) const {
            Latent a=encode(input(x+48,frequency)),b=encode(input(x+56,frequency));
            return sq(a[0]-b[0])+sq(a[1]-b[1]);
        }
    };
    Autoencoder time,frequency;
    void train(const double* x,mt19937_64& rng) {
        time.train(x,false,rng);
        frequency.train(x,true,rng);
    }
    double score(const double* x) const {
        return time.score(x,false)+frequency.score(x,true);
    }
};
struct Contrastive {
    using Code=array<double,4>;
    array<Code,4> filter;
    static double sim(const Code& u,const Code& v) {
        return inner_product(u.begin(),u.end(),v.begin(),0.);
    }
    Code encode(const double* x) const {
        Code h{};
        for(int k=0;k<4;k++) {
            int dilation=1+k/2;
            for(int i=4;i<8;i++) {
                double sum=filter[k][3];
                for(int j=0;j<3;j++) sum+=filter[k][j]*x[i-j*dilation];
                h[k]+=.25*tanh(sum);
            }
        }
        return h;
    }
    void gradient(const double* x,Code g,array<Code,4>& grad) const {
        for(int k=0;k<4;k++) for(int i=4;i<8;i++) {
            int dilation=1+k/2;
            double sum=filter[k][3];
            for(int j=0;j<3;j++) sum+=filter[k][j]*x[i-j*dilation];
            double d=.25*g[k]*(1-sq(tanh(sum)));
            for(int j=0;j<3;j++) grad[k][j]+=d*x[i-j*dilation];
            grad[k][3]+=d;
        }
    }
    void train(const double* x,mt19937_64& rng) {
        normal_distribution<double> gauss(0.,.4);
        for(auto& w:filter) for(auto& v:w) v=gauss(rng);
        for(int it=0;it<32;it++) {
            int off=int(rng()%5);
            Code h[7];
            for(int j=0;j<7;j++) h[j]=encode(x+off+8*j);
            array<Code,4> grad{};
            for(int i=0;i<6;i++) {
                double p[7]{},sum=0;
                for(int j=0;j<7;j++) if(i!=j) { p[j]=exp(2*sim(h[i],h[j])); sum+=p[j]; }
                Code g{};
                for(int j=0;j<7;j++) if(i!=j) {
                    Code other{};
                    double u=2*(p[j]/sum-(j==i+1));
                    for(int k=0;k<4;k++) {
                        g[k]+=u*h[j][k];
                        other[k]=u*h[i][k];
                    }
                    gradient(x+off+8*j,other,grad);
                }
                gradient(x+off+8*i,g,grad);
            }
            for(int k=0;k<4;k++) for(int j=0;j<4;j++) filter[k][j]-=.04*grad[k][j];
        }
    }
    double score(const double* x) const {
        Code a=encode(x+48),b=encode(x+56);
        return 1-sim(a,b)/sqrt(sim(a,a)*sim(b,b)+1e-9);
    }
};

inline double random_intervals(const Cumulative& z,int n,bool narrow,mt19937_64 &rng,double threshold) {
    double best=0;
    int width=n+1;
    for(int r=0;r<20;r++) {
        int begin=int(rng()%(n-8+1)),end=begin+8+int(rng()%(n-begin-8+1));
        if(narrow && end-begin>=width) continue;
        double local=0;
        if(narrow) {
            auto loss=[](Moments a) { return a.n*log((a.q+.25)/a.n); };
            double before=loss(z(begin,end));
            for(int k=begin+4;k<=end-4;k++)
                local=max(local,before-loss(z(begin,k))-loss(z(k,end)));
        } else {
            for(int k=begin+4;k<=end-4;k++) local=max(local,z.gain(begin,k,end));
        }
        if(narrow) {
            if(local>threshold) {width=end-begin;best=local;}
        } else best=max(best,local);
    }
    return best;
}

inline double isolate(const double* x,int n) {
    double best=0;
    for(int span=12;span<=n;span+=8) {
        int begin=n-span;
        double sum[65]{};
        for(int j=begin;j<n;j++) {
            int total=0;
            for(int i=begin;i<n;i++) total+=x[i]<=x[j];
            if(total==span) continue;
            int left=0;
            for(int k=1;k<span;k++) {
                left+=x[begin+k-1]<=x[j];
                sum[k]+=sq(left*span-k*total)/(double(k)*(span-k)*total*(span-total));
            }
        }
        for(int k=4;k<=span-4;k++) best=max(best,sum[k]);
    }
    return best;
}
inline bool smuce(const Cumulative& z,int n,double threshold) {
    double lo=-1e30,hi=1e30;
    for(int length=1;length<=n;length++) {
        double rad=(threshold+sqrt(2*log(exp(1.)*n/length)))/sqrt(double(length));
        for(int i=0;i<=n-length;i++) {
            double center=z(i,i+length).mu();
            lo=max(lo,center-rad);
            hi=min(hi,center+rad);
            if(lo>hi) return true;
        }
    }
    return false;
}

inline double fused_jump(const double* x,int n,double lambda) {
    double y[64],dual[65]{};
    copy_n(x,n,y);
    for(int it=0;it<32;it++) {
        double step=0;
        for(int i=1;i<n;i++) {
            double change=clamp(dual[i]+.5*(y[i]-y[i-1]),-lambda,lambda)-dual[i];
            dual[i]+=change;
            y[i]-=change; y[i-1]+=change;
            step=max(step,abs(change));
        }
        if(step<1e-4) break;
    }
    double best=0;
    for(int i=3;i<n-2;i++) best=max(best,abs(y[i]-y[i-1]));
    return best;
}

inline double forest_split(const double* x,int n,mt19937_64 &rng) {
    double maximum=0;
    for(int k=n/4;k<n-3;k+=max(1,n/6)) {
        double votes[64]{},nt[64]{};
        for(int tree=0;tree<10;tree++) {
            int sample[64]={};
            for(int i=0;i<n;i++) sample[rng()%n]++;
            double cut[3]{},p[4]{};
            for(int node=0;node<3;node++) {
                double best=-1;
                for(int trial=0;trial<5;trial++) {
                    int j=int(rng()%n);
                    while(!sample[j]) j=int(rng()%n);
                    double value=x[j];
                    int size[2]{},pos[2]{};
                    for(int i=0;i<n;i++) if(sample[i] && (!node || (x[i]>cut[0])==(node==2))) {
                        int side=x[i]>value;
                        size[side]+=sample[i]; pos[side]+=sample[i]*(i>=k);
                    }
                    double score=sq(pos[0])/max(1,size[0])+sq(pos[1])/max(1,size[1]);
                    if(score<=best) continue;
                    best=score; cut[node]=value;
                    if(node) for(int b=0;b<2;b++) p[2*(node-1)+b]=(pos[b]+1.)/(size[b]+2.);
                }
            }
            for(int i=0;i<n;i++) if(!sample[i]) {
                int side=x[i]>cut[0];
                votes[i]+=p[2*side+(x[i]>cut[side+1])];
                ++nt[i];
            }
        }
        double score=0,base=double(k)/n;
        for(int i=0;i<n;i++) if(nt[i]) {
            double p=votes[i]/nt[i];
            score+=i<k?log((1-p)/base):log(p/(1-base));
        }
        maximum=max(maximum,score);
    }
    return maximum;
}
inline double sparse_cusum(const Vec* w,int n,int d) {
    Vec sum{},s{},a[64]{};
    Mat gram{};
    for(int i=0;i<n;i++) sum=diff(sum,times(w[i],-1));
    for(int k=1;k<n;k++) {
        s=diff(s,times(w[k-1],-1));
        a[k]=times(diff(s,times(sum,double(k)/n)),sqrt(double(n)/(k*(n-k))));
        Vec v{};
        for(int i=0;i<d;i++) v[i]=copysign(max(0.,abs(a[k][i])-1.3),a[k][i]);
        for(int i=0;i<d;i++) for(int j=0;j<d;j++) gram[i][j]+=v[i]*v[j];
    }
    Vec projection=principal(gram);
    double best=0;
    for(int i=3;i<=n-3;i++) best=max(best,abs(dot(projection,a[i])));
    return best;
}
inline bool kernel_dp(const double* x,int n,double penalty) {
    double dp[65],k[64]{};
    dp[0]=-penalty;
    for(int j=0;j<n;j++) {
        double col=0;
        dp[j+1]=1e30;
        for(int i=j;i>=0;i--) {
            if(i<j) col+=rbf(x[i],x[j]);
            k[i]+=1+2*col;
            dp[j+1]=min(dp[j+1],dp[i]+j+1-i-k[i]/(j+1-i)+penalty);
        }
    }
    return dp[n]<n-k[0]/n-1e-9;
}
inline double hinge_gain(const double* x,int n) {
    double sx=0,tx=0,tail=0,tt=n*(n*n-1.)/12.;
    double center=(n-1)*.5;
    for(int i=0;i<n;i++) {sx+=x[i];tx+=(i-center)*x[i];}
    double best=0,cum=0;
    for(int k=n-2;k>1;k--) {
        cum+=x[k+1];tail+=cum;
        int m=n-k-1;
        if(m<3) continue;
        double sh=m*(m+1.)/2,m2=sh*(2*m+1)/3,th=m2+(k-center)*sh;
        double explained=tail-sh*sx/n-th*tx/tt;
        best=max(best,sq(explained)/max(1e-9,m2-sh*sh/n-th*th/tt));
    }
    return best;
}
inline double isolation_kernel(const double* x,mt19937_64& rng) {
    double ab=0,aa=0,bb=0;
    for(int it=0;it<12;it++) {
        double center[4],r[4];
        for(double& c:center) c=x[rng()%40];
        for(int i=0;i<4;i++) {
            r[i]=1e30;
            for(int j=0;j<4;j++) if(i!=j) r[i]=min(r[i],abs(center[i]-center[j]));
        }
        int a[4]{},b[4]{};
        for(int j=40;j<64;j++) {
            int k=0;
            for(int i=1;i<4;i++) if(abs(center[i]-x[j])<abs(center[k]-x[j])) k=i;
            if(abs(x[j]-center[k])<=r[k]) ++(j<52?a:b)[k];
        }
        for(int i=0;i<4;i++) {ab+=a[i]*b[i];aa+=sq(a[i]);bb+=sq(b[i]);}
    }
    if(!aa && !bb) return 0;
    return 1-ab/sqrt(aa*bb+1e-9);
}

inline double graph_trajectory(const Vec* w,int d) {
    Vec graph[3]{};
    for(int i=0;i<3;i++) {
        Mat c=cov(w+16+16*i,16,d);
        Mat theta=inverse(c,d,.10);
        double step=.025/sq(1+c[0][0]+c[1][1]+c[2][2]);
        for(int it=0;it<6;it++) {
            Mat gradient=inverse(theta,d,0.);
            for(int r=0;r<d;r++) for(int j=0;j<d;j++) {
                double v=theta[r][j]+step*(gradient[r][j]-c[r][j]);
                theta[r][j]=j==r?v:copysign(max(0.,abs(v)-step*.10),v);
            }
        }
        int p=0;
        for(int r=0;r<d;r++) for(int j=0;j<r;j++)
            graph[i][p++]=-theta[r][j]/sqrt(max(1e-8,theta[r][r]*theta[j][j]));
    }
    return abs(norm2(diff(graph[1],graph[2]))-norm2(diff(graph[0],graph[1])));
}

struct Monitor {
    int id,d;
    double m;
    mt19937_64 rng;
    Control ctrl;
    Geometric geometry;
    Contrastive contrast;
    Tire tire;
    Sliced sliced;
    Watch watch;
    DistanceTracker track;
    double sequential=0;
    int64_t last=-1000;
    bool raised=false;

    Monitor(int method,const Input& input)
        :id(method),d(input.d),m(input.config==0?.83:input.config==1?1.:1.22),
         rng(input.seed),ctrl(id,d,m,rng) {}

    static bool continuous(int id) {
        return id==169 || (id>=171 && id<=184) || id==188 || id==189 || id==195
                || id==199 || id==200 || id==204 || id==206;
    }
    void initialize(const double* x,const Vec* w) {
        if(id==176) ctrl.width=64;
        if(id==203) geometry.fit(x);
        if(id==227) tire.train(x,rng);
        if(id==228) contrast.train(x,rng);
        if(id==218) sliced.start(d,rng);
        if(id==217) { copy_n(w+48,16,watch.buf); watch.size=16; }
        if(id==181) { ctrl.qt.train(w,d,rng); copy_n(ctrl.qt.prob,8,ctrl.cell.begin()); }
        if(id==200 || id==204) ctrl.bank.start(x,rng);
        if(id==169 || id==182 || id==183 || id==184 || id==188 || id==189 || id==206)
            for(int i=0;i<64;i++) ctrl.next(x+i-63,w+i-63,i);
    }
    bool segmented(const double* x,const Vec* w,int t) {
        int n=int(min<int64_t>(64,t-last));
        if(n<12) return false;
        const double* z=x+64-n;
        double threshold=sq(m);
        switch(id) {
        case 219: return binary_split(Cumulative(z,n),n)>16.*threshold;
        case 220: return pelt(Cumulative(z,n),n,17.*threshold);
        case 221: return bottom_up(Cumulative(z,n),n,16*threshold);
        case 222: {
            if(n<24) return false;
            Cumulative v(x+40,24);
            return v.gain(0,16,24)>14*threshold;
        }
        case 223: return energy(z,n)>9.5*threshold;
        case 224: return greedy_gaussian(Cumulative(z,n),n)>20*threshold;
        case 225: return information_gain(w+64-n,n,d)>6*threshold;
        case 230: return random_intervals(Cumulative(z,n),n,false,rng,0)>17*threshold;
        case 231: return isolate(z,n)>6.1*threshold;
        case 232: return random_intervals(Cumulative(z,n),n,true,rng,16*threshold)>0;
        case 233: return smuce(Cumulative(z,n),n,1.42*m);
        case 234: return fused_jump(z,n,4.4*m)>.65*m;
        case 235: return forest_split(z,n,rng)>5.5*m;
        case 236: return sparse_cusum(w+64-n,n,d)>4.4*m;
        case 237: return kernel_dp(z,n,3.8*threshold);
        case 238: return hinge_gain(z,n)>15*threshold;
        }
        return false;
    }
    bool local(const double* x,const Vec* w,int t) {
        switch(id) {
        case 170: return sig_mmd(x)>4.5*m;
        case 185: return scan_b(x,8,7)>.49*m;
        case 186: {
            double maximum=0;
            for(int n:{4,8,12,16,20,24,28,32}) maximum=max(maximum,n*scan_b(x,n,64/n-1));
            return maximum>6.8*m;
        }
        case 187: {
            Neighbors graph(x,1,32,3);
            double best=0;
            for(int k=8;k<=28;k++) {
                double expected=6.*k*(32-k)/31;
                best=max(best,(expected-graph.crossing(k))/sqrt(expected));
            }
            return best>3.9*m;
        }
        case 190: return temporal_hsic(x+32)>1.17*m;
        case 191: {
            Vec u=principal(cov(w,32,d));
            Seq projections;
            for(int j=0;j<64;j++) projections[j]=dot(u,w[j]);
            double s=histogram_distance(projections.data());
            double score=track.step(s,.06);
            sequential=max(0.,sequential+score-.6);
            return sequential>7.5*m;
        }
        case 192: {
            double dist=histogram_distance(x);
            double score=track.step(dist,.08);
            return abs(score)>4.3*m;
        }
        case 193: {
            Neighbors g(x,4,36,3);
            double best=0;
            for(int k=10;k<=31;k++) best=max(best,g.balanced(k,false));
            return best>.5+.34*m;
        }
        case 194: return arc_cut(x,false)>1-.24/m;
        case 196: {
            Vec v=principal(cov(w+56,8,d));
            sequential=max(0.,sequential+sq(dot(v,w[55]))-1.6);
            return sequential>21*m;
        }
        case 197: return fisher_trace(w,d)>(2.2+d*.70)*m;
        case 198: return confidence_gap(x,m)>0;
        case 201: {
            double best=0;
            for(int k:{8,16,24,28}) best=max(best,split_logit(x+32,k));
            return best>6.5*m;
        }
        case 202: sequential=max(0.,sequential+nn_score(x,rng)-.25); return sequential>3.8*m;
        case 203: return geometry.step(x)>12*m;
        case 205: return acf_manifold_glr(w,d)>6.8*m;
        case 207: return kdq_kl(w,d)>37*m;
        case 208: return polya(x)>5*m;
        case 209: return clustered_ad(w,d)>5.6*m;
        case 210: return lda_auc(x)>.5+.26*m;
        case 211: return ensemble_ks(w,d,rng)>.46*m;
        case 212: case 213: return permuted_drift(x,id,rng)>4.9*m;
        case 214: return one_class(x)>.64*m;
        case 215: return mixture_ll(x)>6.3*m;
        case 216: return boundary_drift(x)<exp(-3.3*m);
        case 217: return watch.step(w+60,m);
        case 218: return sliced.step(w,m);
        case 226: {
            Neighbors g(x,6,40,3);
            double best=0;
            for(int k=8;k<=34;k++) best=max(best,g.balanced(k,true));
            return best>.5+.32*m;
        }
        case 227: return tire.score(x)>2.25*sq(m);
        case 228: return contrast.score(x)>1.42*m;
        case 229: return arc_cut(x,true)>5.2*m;
        case 239: return isolation_kernel(x,rng)>.55*m;
        case 240: return graph_trajectory(w,d)>1.95*m;
        }
        return segmented(x,w,t);
    }
    int stride() const {
        if(continuous(id) || id==196 || id==198 || id==203 || id==227 || id==228 || id==222) return 1;
        switch(id) {
        case 170: case 185: case 191: case 192: case 202: case 207: case 208: case 209:
        case 210: case 211: case 212: case 213: case 214: case 215: case 216: case 218:
        case 235: case 240: return 8;
        case 186: case 187: case 190: case 193: case 194: case 201: case 205: case 217:
        case 223: case 226: case 229: case 231: case 234: case 237: case 239: return 4;
        }
        return 2;
    }
    bool decision(const double* x,const Vec* w,int t) {
        if(continuous(id)) {
            if(t-last==16 && ctrl.restart(x,w)) {
                raised=false;
                return false;
            }
            bool crossed=ctrl.next(x,w,t);
            if(id==177 && t%2) return false;
            bool emit=crossed && !raised && t-last>16;
            raised=crossed;
            if(!emit) return false;
        } else {
            if((t+(id==217))%stride()) return false;
            bool high=local(x,w,t);
            bool emit=high && !raised && t-last>=12;
            raised=high;
            if(!emit) return false;
            sequential=0;geometry.accum=0;
        }
        last=t;
        return true;
    }
};

inline void run(int id,const Input& a,Output& out) {
    Monitor m(id,a);
    alignas(64) Vec w[128]{};
    alignas(64) double x[128]{};
    Vec mu{},scale{};
    for(int t=0;t<a.n;t++) {
        int pos=t%64;
        Vec value{};
        for(int j=0;j<a.d;j++) value[j]=a(t,j);
        if(t<64) {
            w[t]=value;
            if(t==63) {
                for(int j=0;j<a.d;j++) {
                    const auto [mean,scatter]=centered_moments<long double>(64,[&](int i){return w[i][j];});
                    mu[j]=mean;
                    scale[j]=1/sqrt(max(scatter/63.,1e-20));
                }
                for(int i=0;i<64;i++) {
                    for(int j=0;j<a.d;j++) w[i][j]=clamp((w[i][j]-mu[j])*scale[j],-15.,15.);
                    w[i+64]=w[i]; x[i]=x[i+64]=w[i][0];
                }
                m.initialize(x+64,w+64);
            }
            out.put(t,0);
        } else {
            for(int j=0;j<a.d;j++) value[j]=clamp((value[j]-mu[j])*scale[j],-15.,15.);
            w[pos]=w[pos+64]=value;
            x[pos]=x[pos+64]=value[0];
            out.put(t,m.decision(x+pos+1,w+pos+1,t));
        }
    }
}
}

inline bool detect(int id,const Input& a,Output& out) {
    if(id<169 || id>240 || a.d<1 || a.d>3) return false;
    if((id==225 || id==240) && a.d==1) return false;
    regime_detectors::run(id,a,out);
    return true;
}

inline std::map<int,std::string> detector_methods() {
    return {
        {169,"Bayesian online change point detection uses a Student’s t predictive distribution, a normal-inverse-gamma prior and a constant change probability of 0.005 per step."},
        {170,"A linear kernel measures maximum mean discrepancy (MMD) between time and value path signatures through order two, augmented with selected third-order integrals."},
        {171,"A two-sided Shewhart chart applies fixed control limits to standardized observations within each monitoring period."},
        {172,"Two one-sided Gaussian CUSUM statistics accumulate standardized deviations in opposite directions and reset to zero whenever their totals turn negative."},
        {173,"A two-sided exponentially weighted moving average gives the current standardized observation a weight of 0.20."},
        {174,"The two-sided Gaussian implementation updates separate likelihood ratios for shifts of plus and minus one standard deviation and monitors the larger score."},
        {175,"A two-sided Gaussian moving sum monitors the deviation of eight consecutive observations from their expected total."},
        {176,"This adaptation maps up to 64 values into the unit interval and retains the first significant recent segment, with at least six observations on either side of the split."},
        {177,"A two-sample Kolmogorov-Smirnov statistic compares the recent window with a reference sample drawn without replacement."},
        {178,"Gaussian FOCuS maintains two convex hulls of cumulative sums to search for positive and negative shifts of unknown size."},
        {179,"OCD combines a likelihood score for each coordinate with the summed squared deviations of the remaining coordinates over the same period."},
        {180,"This 64-point adaptation measures the range of cumulative deviations scaled by elapsed time and uses a Bartlett variance estimate with three lags."},
        {181,"A randomized QuantTree defines eight cells. Exponentially smoothed cell frequencies feed a Pearson distance score with a fixed threshold."},
        {182,"NEWMA compares two exponentially weighted averages of 12 random Fourier features, with update weights of 0.25 and 0.03."},
        {183,"This adaptation maximizes weighted squared MMD across exponentially sized blocks using a kernel of rank at most seven built from radial basis functions."},
        {184,"Online MMD uses 12 random Fourier features and stores candidate split points at powers-of-two intervals, so storage grows logarithmically with the series length."},
        {185,"Scan B averages Gaussian kernel comparisons between the current eight-point block and seven equally sized reference blocks."},
        {186,"This adaptation maximizes a scaled, unbiased estimate of squared MMD over eight block sizes using a rolling reference sample."},
        {187,"A directed three-neighbor graph measures the shortfall in links between periods relative to the expected count under no change, with updates every four observations."},
        {188,"NOUGAT uses seven fixed Gaussian basis functions and updates its density comparison by gradient descent on two adjacent 16-point windows."},
        {189,"Incremental least-squares density difference estimation uses seven Gaussian basis functions, their integrated Gram matrix and one gradient update per observation."},
        {190,"DAWIDD uses a Gaussian kernel dependence statistic (HSIC) between value and time every four steps, with a threshold chosen during validation."},
        {191,"PCA-CD compares eight-bin histograms along the first principal component using Hellinger distance and accumulates positive deviations every eight observations."},
        {192,"HDDDM tracks Hellinger distance between rolling histograms and standardizes deviations using an exponentially updated mean and variance."},
        {193,"This adaptation scores 36 four-point subsequences by balanced classification accuracy every four observations. Each query has three neighbors that do not overlap it."},
        {194,"A backward matrix profile covers 40 subsequences. Every four observations, FLOSS subtracts the five unavoidable crossings and normalizes the remaining count by its expectation over eligible predecessors."},
        {195,"Two CUSUM statistics accumulate differences in Hyvärinen scores between a standard Gaussian model and Gaussian alternatives with standard deviations of 2 and 0.5."},
        {196,"Subspace-CUSUM accumulates squared projections onto the leading covariance direction, estimated from the eight observations available after the point being scored."},
        {197,"This adaptation sums the traces of Fisher matrices formed in both directions from regularized covariance estimates and applies an empirical threshold."},
        {198,"The method compares cumulative intersections of forward and backward Gaussian confidence intervals at matching split points within the latest 64 observations."},
        {199,"The detector averages eight Gaussian likelihood-ratio processes with equal weights, adding a new starting point at each update."},
        {200,"This inductive conformal adaptation randomizes ties in absolute-deviation ranks, combines four power betting functions and applies an empirical threshold."},
        {201,"Every four observations, a regularized logistic model measures the contrast across four candidate boundaries using features of return level and magnitude."},
        {202,"NN-CUSUM uses six tanh units and a logistic objective to distinguish two time periods. It scores held-out observations every eight steps."},
        {203,"This degree-zero PL-CUSUM adaptation uses connected components and the first two spectral moments at three radii, with no labeled training data."},
        {204,"A Pólya predictive distribution updates the expected ranks, and four betting functions track changes in location and spread."},
        {205,"This adaptation fits three local rank-one subspaces at two scales to complete data and evaluates a generalized likelihood ratio on residuals every four observations."},
        {206,"ChangeFinder passes exponentially smoothed prediction losses from one first-order autoregressive model to a second, then smooths the second model’s losses."},
        {207,"A kdqTree of depth four measures symmetric Kullback-Leibler divergence across leaf counts and compares it with an empirical threshold."},
        {208,"BNDM uses a four-level Pólya tree with standard normal quantile boundaries and a beta-binomial marginal likelihood ratio."},
        {209,"CSDDM fits two centroids on the first principal component and applies a within-group Anderson-Darling statistic weighted by the multiplicity of tied values."},
        {210,"D3 uses a univariate linear classifier and estimates the area under the ROC curve by two-fold cross-validation."},
        {211,"EDFS runs Kolmogorov-Smirnov tests on each channel, takes a majority vote within each random subset and triggers if any subset votes for change."},
        {212,"This adaptation compares squared Euclidean distances between ordered 32-point vectors against distances from 16 permutations of the reference block."},
        {213,"This adaptation measures local sample imbalance on a four-neighbor graph and standardizes the result using 16 label permutations."},
        {214,"OCDD fits a one-class support vector machine with a Gaussian kernel by dual optimization and monitors the fraction of recent observations it rejects."},
        {215,"SPLL fits a two-component Gaussian mixture with shared variance and standardizes the negative log-likelihood score against the reference sample."},
        {216,"This adaptation uses two centroids, sets of nearest neighbors across the cluster boundary and a two-sided beta test with a uniform prior."},
        {217,"WATCH computes exact optimal transport with Euclidean distance between four reference blocks and a new batch of four observations."},
        {218,"Sliced Wasserstein distance uses six random projections and an adaptive threshold based on the historical 95th percentile."},
        {219,"Gaussian binary segmentation flags the first accepted split in a rolling history of at most 64 observations."},
        {220,"PELT minimizes the sum of squared residuals plus a fixed penalty per change, pruning candidate split points during dynamic programming."},
        {221,"Bottom-up segmentation starts with two-point blocks and merges the adjacent pair with the smallest increase in squared error."},
        {222,"The score is the reduction in the sum of squared errors when a 24-point window is split into blocks of 16 and eight."},
        {223,"This adaptation maximizes an unbiased energy statistic for the first split, requiring at least five observations per side and checking a validation threshold every four steps."},
        {224,"Greedy Gaussian segmentation scores the first break by the gain in Gaussian log-likelihood with regularized variance estimates."},
        {225,"IGTS searches for the first split that maximizes information gain over the positive magnitudes of three return series."},
        {226,"ClaSP constructs a macro F1 classification profile using three nearest neighbors and locally standardized six-point subsequences, updated every four steps."},
        {227,"TIRE trains separate time-domain and frequency-domain autoencoders during warm-up, penalizing variation in selected features between adjacent windows."},
        {228,"This compact TS-CP² implementation trains four dilated causal filters with an InfoNCE contrastive objective and scores cosine dissimilarity."},
        {229,"This adaptation combines weighted chains of up to two backward links with a reduction in discrete entropy across a candidate split."},
        {230,"Wild binary segmentation uses the maximum Gaussian mean contrast over 20 randomly sampled intervals to identify a first break."},
        {231,"NPID averages squared, standardized CUSUM contrasts over the empirical distribution within progressively longer backward intervals."},
        {232,"Narrowest-over-threshold detection searches 20 random intervals for a variance change around a fixed mean and selects the shortest qualifying interval."},
        {233,"Gaussian SMUCE checks whether any constant level satisfies all the multiscale constraints over the available observations."},
        {234,"A one-dimensional fused lasso solver uses dual coordinate updates for up to 32 passes over the data."},
        {235,"This adaptation uses ten randomized depth-two trees and evaluates logistic likelihood gains using out-of-bag predictions."},
        {236,"Inspect applies soft thresholding to the multivariate CUSUM matrix and projects the original contrasts onto the leading left singular vector of the thresholded matrix."},
        {237,"Kernel change point detection uses dynamic programming with a Gaussian kernel and signals when the optimal penalized segmentation costs less than a single segment."},
        {238,"This adaptation fits a continuous piecewise linear regression with one possible slope change and searches the eligible interior knots."},
        {239,"iCID uses 12 random isolation partitions and measures cosine similarity between the regional frequency profiles of two 12-point blocks."},
        {240,"This adaptation estimates three partial correlation graphs using six proximal updates with a covariance-dependent step size. It takes the absolute difference between consecutive squared graph distances."}
    };
}
