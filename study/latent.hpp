#pragma once
#include "api.hpp"

namespace latent_filter {

using namespace std;
using Vec = array<double,3>;
using Mat = array<Vec,3>;
inline constexpr double pi = numbers::pi;
inline constexpr int max_modes=48;
inline double sq(double x) { return x*x; }
inline double limit(double x) { return clamp(x,-12.,12.); }
inline double sigma(double x) { return 1./(1.+exp(-limit(x))); }
inline double gauss(double e,double v) {
    return exp(-.5*sq(e)/v)/sqrt(v);
}
inline double log_gauss(double e,double v) {
    return -.5*(sq(e)/v+log(v));
}
template<class V> inline void relative_weights(V &scores) {
    const double high=*max_element(scores.begin(),scores.end());
    for(double &p:scores) p=exp(p-high);
}
template<class V> inline int mode(const V &v) { return int(max_element(v.begin(),v.end())-v.begin()); }
template<class V> inline void norm(V &v) {
    double z=1./accumulate(v.begin(),v.end(),0.);
    for(double &p:v) p*=z;
}
inline double stay(int c) { return array{.965,.99,.997}[c]; }
inline Mat chain(double h) {
    Mat a{};
    for(int i=0;i<3;i++) for(int j=0;j<3;j++) a[i][j]=(i==j?h:(1.-h)*.5);
    return a;
}
inline Vec predict(const Vec &p,const Mat &tr) {
    Vec q{};
    for(int i=0;i<3;i++) for(int j=0;j<3;j++) q[j]+=p[i]*tr[i][j];
    return q;
}
struct Scale {
    double n=0, mean=0, m2=0;
    double step(double x) {
        double d=x-mean;
        mean+=d/++n;
        m2+=d*(x-mean);
        return m2>0?limit((x-mean)*sqrt(n/m2)):0.;
    }
};
struct Normalizer {
    array<Scale,3> scales{};
    Vec next(const Input &a,int t) {
        Vec x{};
        for(int j=0;j<min(3,a.d);j++) x[j]=scales[j].step(a(t,j));
        return x;
    }
};
struct Running {
    double mass=0, m=0, v=1;
    void update(double x,double w) {
        double d=x-m,k=w/(mass+=w);
        m+=k*d;
        v=clamp(v+k*((x-m)*d-v),.005,100.);
    }
};
struct AR {
    double xx=16, xy=0, sx=0, sy=0,n=16;
    double slope() const { return clamp((xy-sx*sy/n)/max(.001,xx-sx*sx/n),-.995,.995); }
    double mu(double x) const { return sy/n+slope()*(x-sx/n); }
    void add(double x,double y,double w) {
        xx+=w*x*x; xy+=w*x*y; sx+=w*x; sy+=w*y; n+=w;
    }
};
struct Student {
    double mass=0,m=0,ss=0,normc=0,scale=0,ex=0;
    bool stale=true;
    void refresh() {
        if(stale) {
            double k=mass+.75,df=mass+4.;
            double var=(2.5+ss+.75*mass*m*m/k)*(k+1.)/k+.005*df;
            scale=1./var;
            ex=.5*(df+1.);
            normc=(df>80?.5*log(.5*df)-.25/df:lgamma(ex)-lgamma(.5*df))-.5*log(var);
            stale=false;
        }
    }
    double logp(double x) {
        refresh();
        return normc-ex*log1p(sq(x-m*mass/(mass+.75))*scale);
    }
    double score(double x) {
        refresh();
        const double e=x-m*mass/(mass+.75);
        return -2.*ex*e*scale/(1.+sq(e)*scale);
    }
    void add(double x,double w=1.) {
        double d=x-m;
        m+=w*d/(mass+=w);
        ss+=w*d*(x-m);
        stale=true;
    }
};
struct Flow {
    double w=0;
    double forward(double x) const { return x+w*tanh(x); }
    double jac(double x) const { return 1.+w*(1.-sq(tanh(x))); }
    double input_score(double x,double score) const {
        const double r=tanh(x),j=1.+w*(1.-r*r);
        return score*j-2.*w*r*(1.-r*r)/j;
    }
    void train(double x,double score,double weight) {
        double r=tanh(x);
        w=clamp(w+.008*weight*limit(score*r+(1.-r*r)/jac(x)),-.8,3.);
    }
};
struct Mode {
    Student emit;
    AR ar;
    array<Flow,3> flow;
    double tables=0,persist=0,redirect=0,base=2.7,beta=-.15;
    int group=0;
    array<double,16> exits{},visits{};
};
inline int draw(const vector<double> &weights,mt19937_64 &rng) {
    double u=generate_canonical<double,53>(rng)*accumulate(weights.begin(),weights.end(),0.);
    int last=0;
    for(int j=0;j<int(weights.size());j++) if(weights[j]>0.) {
        if(u<weights[j]) return j;
        u-=weights[j];
        last=j;
    }
    return last;
}
inline void franchise(int id,const Input &a,Output &out) {
    vector<Mode> states(1);
    vector<vector<double>> count(1,vector<double>(1));
    vector<double> scores,base;
    mt19937_64 rng(a.seed);
    auto uniform=[&](){return generate_canonical<double,53>(rng);};
    double alpha=2.,gamma=array{1.8,1.,.55}[a.config],sticky=array{7.,24.,65.}[a.config];
    double tables=0.,lastx=0,latent=0,P=1.;
    int prev=0,age=0,groups=0,B=id==2?array{3,5,8}[a.config]:1;
    array<double,8> batch{};
    Normalizer N;
    for(int t=0;t<a.n;t++) {
        Vec channels=N.next(a,t);
        const double x=channels[0];
        batch[t%B]=x;
        if(t%B!=B-1) { out.put(t,t>=B?prev:-1); continue; }
        const int K=int(states.size())-1;
        const double z=alpha/(tables+gamma);
        auto &old=states[prev];
        const double gate=id==3?(old.persist+sticky)/(old.persist+old.redirect+sticky+2.):
                          id==4?sigma(old.base+old.beta*abs(lastx)):0.;
        int bucket=min(15,int(bit_width(unsigned(age))));
        const double hazard=(old.exits[bucket]+1.)/(old.visits[bucket]+1.+sticky);
        double total=0;
        const int active=K+(K<max_modes);
        scores.resize(active); base.resize(active);
        for(int k=0;k<active;k++) {
            double mass=z*(k==K?gamma:states[k].tables);
            if(id==44 && k!=K && states[k].group==old.group) mass*=8.;
            if(id==12 && k!=K) mass*=exp(-.8*sq(old.emit.m-states[k].emit.m));
            base[k]=mass;
            scores[k]=(id==5 && k==prev && K>0)?0.:count[prev][k]+mass;
            if(id==45) scores[k]=count[prev][k]+(k==K?gamma/(1.+K):alpha/(1.+K));
            total+=scores[k];
        }
        double high=-numeric_limits<double>::infinity();
        for(int k=0;k<active;k++) {
            Mode &s=states[k];
            double prob=scores[k];
            if(K>0 && (id==3 || id==4)) prob=(1.-gate)*prob/total+(k==prev?gate:0.);
            else if(K>0 && id==5) prob=k==prev?1.-hazard:hazard*prob/total;
            else if(k==prev && k<K && id!=2) prob+=sticky;
            double ll=0;
            if(id==14) {
                double var=sq(s.ar.slope())*P+.3+.5*s.emit.ss/(s.emit.mass+2.);
                ll=log_gauss(x-s.ar.mu(latent),var+.15);
            } else if(id==16) {
                for(int j=0;j<min(a.d,3);j++) {
                    double y=channels[j];
                    ll+=s.emit.logp(s.flow[j].forward(y))+log(s.flow[j].jac(y));
                }
            } else for(int i=0;i<B;i++) ll+=s.emit.logp(batch[i]);
            scores[k]=log(prob)+ll;
            high=max(high,scores[k]);
        }
        for(double &p:scores) p=exp(p-high);
        const int chosen=draw(scores,rng);
        const bool same=K>0 && prev==chosen;
        if(chosen==K) {
            states[chosen].group=(K && uniform()<.67)?old.group:groups++;
            states.emplace_back();
            count.emplace_back(K+1,0.);
            for(auto &r:count) r.push_back(0.);
        }
        auto &s=states[chosen];
        if(K==0) { s.tables++;tables++; }
        else {
            auto &o=states[prev];
            bool route=true;
            if(id==3 || id==4) {
                double frac=(count[prev][chosen]+base[chosen])/total;
                bool persist=same && uniform()*(gate+(1.-gate)*frac)<gate;
                route=!persist;
                o.persist+=persist; o.redirect+=!persist;
                double e=.035*(double(persist)-gate);
                o.base=clamp(o.base+e,-5.,7.);
                o.beta=clamp(o.beta+e*abs(lastx),-3.,3.);
            } else if(id==5) {
                o.visits[bucket]++;
                o.exits[bucket]+=!same;
                route=!same;
            }
            if(route) {
                if(id==45) {
                    count[prev][chosen]+=1.;
                    if(!same) count[chosen][prev]+=1.;
                } else {
                    double sticky_mass=(same&&id!=3&&id!=4&&id!=2)?sticky:0.;
                    if(chosen==K || uniform()*(base[chosen]+sticky_mass+count[prev][chosen])<base[chosen]) {
                        s.tables++; tables++;
                    }
                    count[prev][chosen]++;
                }
            }
        }
        if(id==14) {
            double var=sq(s.ar.slope())*P+.3+.5*s.emit.ss/(s.emit.mass+2.);
            double pred=s.ar.mu(latent),gain=var/(var+.15);
            double znew=pred+gain*(x-pred);
            s.ar.add(latent,znew,1.); s.emit.add(znew-pred);
            latent=znew; P=(1.-gain)*var;
        } else if(id==16) {
            Vec values{};
            for(int j=0;j<min(a.d,3);j++) {
                double y=channels[j];
                values[j]=s.flow[j].forward(y);
                s.flow[j].train(y,s.emit.score(values[j]),1.);
            }
            for(int j=0;j<min(a.d,3);j++) s.emit.add(values[j]);
        } else for(int i=0;i<B;i++) {
            double w=id==2?1./(1.+sq(batch[i]-s.emit.m)/4.):1.;
            s.emit.add(batch[i],w);
        }
        age=same?age+1:1;
        prev=chosen; lastx=x;
        out.put(t,chosen);
    }
}

struct Expert {
    Running err;
    AR ar;
    Flow flow;
    double m=0,P=1,garch=1,intercept=0,input=.3,recur=.5,out=.4,h=0;
};
inline void scalar(int id,const Input &a,Output &out) {
    Scale sx,sy,sz;
    Vec p{.2,.6,.2}, logit{}, beta{-.15,0.,.15};
    array<array<double,32>,3> ages{},next{};
    for(int k=0;k<3;k++) ages[k][0]=p[k];
    array<Expert,3> expert;
    const double h=stay(a.config);
    const double persistence=log(h/(1.-h));
    for(int k=0;k<3;k++) {
        Expert &s=expert[k];
        double d=k-1;
        s.err={18.,0.,array{.18,.8,2.4}[k]};
        s.ar.xy=16*.45*d; s.ar.sy=16*.25*d;
        s.intercept=.22*d;
        s.input+=d*.3; s.recur+=.3*d; s.out+=.5*d;
        s.garch=s.err.v;
        s.flow.w=d*.23;
        logit[k]=persistence;
    }
    const Mat fixed=chain(h);
    double lag=0.,aux=0.,context=0.;
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t)), g=a.d>=2?sy.step(a(t,1)):0.;
        double cov=a.d>=3?sz.step(a(t,2)):0.;
        Mat tr=fixed;
        if(id==18 || id==21) {
            for(int j=0;j<3;j++) {
                double ctx=id==21?expert[j].h:expert[j].m;
                for(int k=0;k<3;k++)
                    tr[j][k]*=exp(clamp(1.4*ctx*(k-1),-10.,10.));
                norm(tr[j]);
            }
        }
        if(id==20) {
            next={};
            for(int j=0;j<3;j++) {
                double lambda=(1.-h)*exp(clamp(.6*expert[j].m,-2.,2.));
                double leave=0.;
                for(int r=0;r<32;r++) {
                    double risk=lambda*(r+1);
                    double exit=r==31?1.:risk/(1.+risk);
                    leave+=ages[j][r]*exit;
                    if(r<31) next[j][r+1]=ages[j][r]*(1.-exit);
                }
                double choice=sigma(expert[j].m);
                tr[j][j]=p[j]>0.?clamp(1.-leave/p[j],0.,1.):0.;
                tr[j][(j+1)%3]=(1.-tr[j][j])*choice;
                tr[j][(j+2)%3]=(1.-tr[j][j])*(1.-choice);
                next[(j+1)%3][0]+=leave*choice;
                next[(j+2)%3][0]+=leave*(1.-choice);
            }
        }
        if(id==17 || id==34 || id==36) {
            for(int j=0;j<3;j++) {
                double r=sigma(logit[j]+(id==34?0.:beta[j]*context));
                for(int k=0;k<3;k++) tr[j][k]=k==j?r:.5*(1.-r);
            }
        }
        if(id==24) {
            for(int j=0;j<3;j++) for(int k=0;k<3;k++)
                tr[j][k]=(k==j?h:0.)+(1.-h)/3.;
        }
        Vec q=predict(p,tr),w{},ll{};
        if(id==20) for(int k=0;k<3;k++)
            q[k]=accumulate(next[k].begin(),next[k].end(),0.);
        const bool switching=id==18||id==19||id==20||id==21;
        if(id==33) {
            for(int k=0;k<3;k++) {
                auto &s=expert[k];
                double b=s.ar.slope(),loc=s.ar.mu(0)/(1.-b);
                q[k]=log_gauss(lag-loc,s.err.v/(1.-b*b))+(k==1?log(array{.6,1.,2.}[a.config]):0.);
            }
        }
        Vec mu{},var{},obs{},prior_m{},prior_P{},der{},hidden{};
        for(int k=0;k<3;k++) {
            auto &s=expert[k];
            const double b=k-1;
            double y=x,m=s.ar.mu(lag),v=s.err.v,jac=1.;
            switch(id) {
                case 7: {
                    double alpha=.045+.03*b,omega=.035+.012*b;
                    s.garch=omega*array{.17,.85,3.8}[k]+alpha*lag*lag+(1.-omega-alpha)*s.garch;
                    v=s.garch; m=0.;
                    break;
                }
                case 15:
                    y=s.flow.forward(x); jac=s.flow.jac(x);
                    m=s.intercept; break;
                case 17:
                    m=s.intercept+s.input*aux+s.out*max(0.,aux);
                    v=clamp(s.err.v*exp(limit(s.recur*abs(aux))),.01,100.);
                    break;
                case 18: case 19: case 20: case 21: {
                    double u=0.,second=0.;
                    for(int j=0;j<3;j++) {
                        double share=q[k]>0.?p[j]*tr[j][k]/q[k]:0.;
                        u+=share*expert[j].m;
                        second+=share*(expert[j].P+sq(expert[j].m));
                    }
                    double state_v=max(0.,second-u*u);
                    double L=s.ar.slope();
                    if(id==18) m=s.ar.mu(u);
                    else {
                        hidden[k]=tanh(s.input*u+s.recur*(id==21?s.h:0.)+s.intercept);
                        m=s.out*hidden[k]+.2*b;
                        L=s.out*s.input*(1.-sq(hidden[k]));
                    }
                    prior_m[k]=u; prior_P[k]=L*L*state_v+.75*s.err.v;
                    v=prior_P[k]+.15; break;
                }
                case 24: {
                    double speed=.1*pow(4.,k), decay=exp(-speed);
                    m=decay*lag+(1.-decay)*(.35*b);
                    v=array{.4,1.,2.8}[k]*(1.-decay*decay);
                    break;
                }
                case 25:
                    hidden[k]=tanh(s.input*lag+s.recur*s.h+s.intercept);
                    m=s.out*hidden[k]; break;
                case 36:
                    m=s.ar.mu(aux); break;
            }
            obs[k]=y;mu[k]=m;var[k]=v;
            if(id==17) {
                double df=3.+2.*k;
                ll[k]=array{.3675525969,.3796066898,.3849914508}[k]*
                     exp(-.5*(df+1.)*log1p(sq(y-m)/(df*v)))/sqrt(v);
            } else ll[k]=log_gauss(y-m,v)+(id==15?log(jac):0.);
        }
        if(id==34 || id==36) relative_weights(ll);
        if(id==17 || id==34 || id==36) {
            for(int k=0;k<3;k++) w[k]=ll[k]*q[k];
        } else {
            for(int k=0;k<3;k++)
                w[k]=ll[k]+(id==33?q[k]:(q[k]>0.?log(q[k]):-numeric_limits<double>::infinity()));
            relative_weights(w);
        }
        const double evidence=accumulate(w.begin(),w.end(),0.);
        norm(w);
        for(int k=0;k<3;k++) {
            Expert &s=expert[k];
            const double e=obs[k]-mu[k],score=limit(e/var[k]),lr=.012*w[k];
            if(id==17||id==34||id==36) {
                double total=0.;
                for(int j=0;j<3;j++) total+=tr[k][j]*ll[j];
                double signal=p[k]*tr[k][k]*(ll[k]-total)/evidence;
                logit[k]=clamp(persistence+.97*(logit[k]-persistence)+(id==34?3.:.25)*signal,-6.,8.);
                if(id!=34) beta[k]=clamp(beta[k]+ .05*signal*context,-3.,3.);
            }
            if(id==20) for(int r=0;r<32;r++)
                ages[k][r]=q[k]>0.?w[k]*(next[k][r]/q[k]):0.;
            if(switching) {
                double gain=prior_P[k]/var[k];
                s.m=mu[k]+gain*e; s.P=.15*gain;
                if(id==18) s.ar.add(prior_m[k],s.m,w[k]);
                else der[k]=prior_m[k];
            }
            if(id==25 || (switching&&id!=18)) {
                if(id==25) der[k]=lag;
                double grad=lr*score*s.out*(1.-sq(hidden[k]));
                s.input=clamp(s.input+grad*der[k],-3.,3.);
                if(id==21||id==25) s.recur=clamp(s.recur+grad*s.h,-2.,2.);
                s.intercept=clamp(s.intercept+grad,-2.,2.);
                s.out=clamp(s.out+lr*score*hidden[k],-3.,3.);
                s.h=hidden[k];
            } else if(id==15) {
                s.flow.train(x,-score,w[k]);
                s.intercept=clamp(s.intercept+lr*score,-3.,3.);
            } else if(id==17) {
                double z2=e*e/var[k],df=3.+2.*k;
                double G=lr*(df+1.)/(df+z2)*score;
                s.intercept=clamp(s.intercept+G,-3.,3.);
                s.input=clamp(s.input+G*aux,-2.,2.);
                s.out=clamp(s.out+G*max(0.,aux),-2.,2.);
                s.recur=clamp(s.recur+lr*.5*((df+1.)*z2/(df+z2)-1.)*abs(aux),-1.,1.);
            } else if(id==6 || id==33 || id==34 || id==36) s.ar.add(id==36?aux:lag,x,w[k]);
            if(id!=7 && id!=24 && id!=17) s.err.update(e,w[k]);
        }
        p=w; lag=x; aux=g;context=cov; out.put(t,mode(p));
    }
}

inline void volatility(const Input &a,Output &out) {
    constexpr int M=18;
    struct Particle { int k; double v; };
    array<Particle,M> pt,copy;
    array<double,M> weights{};
    mt19937_64 rng(a.seed);
    normal_distribution<double> noise;
    Vec center{-1.45,-.2,1.05};
    for(int i=0;i<M;i++) pt[i]={i%3,center[i%3]};
    Scale sx;
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t));
        Vec p{};
        for(int i=0;i<M;i++) {
            auto &s=pt[i];
            if(generate_canonical<double,53>(rng)>stay(a.config)) s.k=(s.k+1+int(rng()&1))%3;
            s.v=.87*s.v+.13*center[s.k]+.28*noise(rng);
            weights[i]=-.5*(sq(x)*exp(-s.v)+s.v);
        }
        relative_weights(weights);
        for(int i=0;i<M;i++) p[pt[i].k]+=weights[i];
        norm(weights);
        double start=generate_canonical<double,53>(rng)/M,cdf=weights[0];
        int j=0;
        for(int i=0;i<M;i++) {
            while(j+1<M && cdf<=start+double(i)/M) cdf+=weights[++j];
            copy[i]=pt[j];
        }
        pt=copy;
        out.put(t,mode(p));
    }
}
inline void factors(int id,const Input &a,Output &out) {
    const int bits=id==9?3+a.config:2,K=1<<bits;
    vector<double> p(K,1./K),var(K),m(K);
    Vec f{.37,.64,1.};
    for(int k=0;k<K;k++) {
        if(id==9) {
            var[k]=1.;
            for(int bit=0;bit<bits;bit++) var[k]*=(k>>bit&1)?1.6:.4;
        } else {
            var[k]=k&1?1.7:.34;
            m[k]=(k&2?.43:-.43)+(id==11?(k&1?.18:-.18):0.);
        }
    }
    Scale sx;
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t));
        if(id==10) {
            array<double,4> q{};
            for(int j=0;j<4;j++) for(int k=0;k<4;k++) {
                double switcher=1.-stay(a.config);
                q[k]+=p[j]*((j>>1)==(k>>1)?(1.-switcher)*(j==k?.90:.10):switcher*.5);
            }
            copy(q.begin(),q.end(),p.begin());
        } else for(int bit=0;bit<bits;bit++) {
            double change=id==9?.5*(1.-pow(.4,ldexp(1.,-2*bit))):
                          bit?1.-stay(a.config):f[a.config]*.12;
            const int s=1<<bit;
            for(int k=0;k<K;k++) if(!(k&s)) {
                double delta=change*(p[k|s]-p[k]);
                p[k]+=delta; p[k|s]-=delta;
            }
        }
        for(int j=0;j<K;j++) p[j]*=gauss(x-m[j],var[j]);
        norm(p);
        out.put(t,id==10?int(p[2]+p[3]>.5):mode(p));
    }
}

inline void threshold(int id,const Input &a,Output &out) {
    constexpr int G=11;
    array<array<AR,2>,G> fits{};
    array<bool,G> state{};
    array<double,G> ll{};
    array<double,4> history{};
    int delay=id==31?array{1,2,4}[a.config]:1;
    Scale sx;
    for(int t=0;t<a.n;t++) {
        const double x=sx.step(a(t)),z=history[t%delay];
        for(int j=0;j<G;j++) {
            double cut=(j-5)*.24;
            double radius=id==32?array{.3,.65,1.}[a.config]:0.;
            if(z>cut+radius) state[j]=true;
            else if(z<=cut-radius) state[j]=false;
            AR &reg=fits[j][state[j]];
            ll[j]=.999*ll[j]-.5*sq(reg.mu(z)-x);
            reg.add(z,x,1.);
        }
        history[t%delay]=x;
        out.put(t,state[mode(ll)]);
    }
}
inline void endogenous(const Input &a,Output &out) {
    Scale sx;
    array<double,2> p{.5,.5};
    double rho=array{.22,.55,.81}[a.config];
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t));
        array<double,2> q{};
        for(int k=0;k<2;k++) {
            double v=k?2.1:.32;
            for(int j=0;j<2;j++) {
                double d=((j?1.:-1.)*1.72+rho*x/sqrt(v))/sqrt(2.*(1-rho*rho));
                q[k]+=p[j]*gauss(x,v)*.5*erfc(k?-d:d);
            }
        }
        norm(q);p=q;
        out.put(t,mode(p));
    }
}
inline void gate_rnn(const Input &a,Output &out) {
    Scale sx;
    Mat W{{{0.,-.2,-.8},{0.,0.,.1},{0.,.2,.7}}};
    Vec gate{-log(stay(a.config)/(1.-stay(a.config))),0.,1.};
    Vec centers{.2,.9,2.1},u{},r{},q{};
    int s=1,old=1;
    double g=0.;
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t)), y=min(x*x,12.);
        if(t) {
            double loss=limit((centers[s]-y)/(1.+y));
            double from=0.;
            for(int k=0;k<3;k++) from+=centers[k]*r[k];
            const double grad=loss*(from-centers[old])*g*(1.-g);
            for(int j=0;j<3;j++) {
                gate[j]=clamp(gate[j]-.01*grad*u[j],-7.,7.);
                for(int k=0;k<3;k++)
                    W[k][j]=clamp(W[k][j]-.01*loss*g*(centers[k]-from)*r[k]*u[j],-4.,4.);
            }
            centers[s]=clamp(centers[s]-.012*loss,.04,5.);
        }
        u={1.,x,abs(x)-.75};
        g=sigma(inner_product(u.begin(),u.end(),gate.begin(),0.)+abs(y-centers[s]));
        for(int k=0;k<3;k++) r[k]=inner_product(u.begin(),u.end(),W[k].begin(),0.);
        relative_weights(r);
        norm(r);
        for(int k=0;k<3;k++) q[k]=g*r[k]+(1.-g)*(k==s);
        old=s; s=mode(q);
        out.put(t,s);
    }
}
inline void hierarchy(int id,const Input &a,Output &out) {
    const int d=min(3,a.d);
    const int states=(1<<d)*(id==23?2:1);
    Normalizer N;
    Vec lag{};
    Mat edges{};
    array<double,16> p{},q{},ll{};
    for(int i=0;i<states;i++) p[i]=1./states;
    const double L=log(stay(a.config)/(1.-stay(a.config)));
    for(int t=0;t<a.n;t++) {
        auto x=N.next(a,t);
        for(int k=0;k<states;k++) {
            double l=1.;
            for(int j=0;j<d;j++) {
                bool high=k>>j&1;
                double coeff=id==22?(high?.33:-.25):0.;
                double avg=0.;
                for(int r=0;r<d;r++) if(r!=j) avg+=edges[j][r]*lag[r];
                l*=gauss(x[j]-coeff*(lag[j]+avg),high?2.1:.27);
            }
            ll[k]=l;
        }
        q.fill(0.);
        for(int i=0;i<states;i++) {
            Vec trans{};
            for(int j=0;j<d;j++) {
                double b=(i>>j&1)?1.:-1.;
                double score=L*b;
                for(int m=0;m<d;m++) if(j!=m) {
                    double peer=(i>>m&1)?1.:-1.;
                    if(id==22) score+=edges[j][m]*peer;
                    if(id==40) score+=.7*peer;
                }
                if(id==23) score+=((i>>d)?1.:-1.)*2.;
                trans[j]=sigma(score);
            }
            for(int k=0;k<states;k++) {
                double mass=p[i];
                if(id==23) mass*=((i>>d)==(k>>d))?stay(a.config):1.-stay(a.config);
                for(int j=0;j<d;j++) mass*=(k>>j&1)?trans[j]:(1.-trans[j]);
                q[k]+=mass*ll[k];
            }
        }
        norm(q);p=q;
        if(id==22) for(int j=0;j<d;j++) for(int m=0;m<d;m++) if(j!=m)
            edges[j][m]=clamp(.95*edges[j][m]+.05*x[j]*lag[m],-1.,1.);
        lag=x;
        if(id==23) out.put(t,accumulate(p.begin()+states/2,p.begin()+states,0.)>.5);
        else out.put(t,mode(p));
    }
}
inline void beta_ar(const Input &a,Output &out) {
    const int d=min(3,a.d);
    const double h=stay(a.config);
    Normalizer N;
    Vec lag{};
    array<AR,3> ar{};
    array<Running,3> res{};
    for(int k=0;k<3;k++) {
        ar[k].xy=(k-1)*11.;
        res[k]={15.,0.,.25+.73*k};
    }
    Mat p{},odds{};
    array<int,3> mask{7,7,7};
    for(Vec &v:p) v.fill(1./3.);
    for(int t=0;t<a.n;t++) {
        auto x=N.next(a,t);
        int tuple=0;
        Mat error{};
        for(int j=0;j<d;j++) {
            Vec w{};
            int K=popcount(unsigned(mask[j]));
            for(int k=0;k<3;k++) {
                double y=ar[k].mu(lag[j]);
                error[j][k]=x[j]-y;
                w[k]=log(h*p[j][k]+(1.-h)/K)+log_gauss(error[j][k],res[k].v);
            }
            for(int k=0;k<3;k++) {
                const int u=(k+1)%3,v=(k+2)%3;
                double other=-numeric_limits<double>::infinity();
                if(mask[j]>>u&1)other=w[u];
                if(mask[j]>>v&1)other=max(other,w[v])+log1p(exp(-abs(w[v]-other)));
                odds[j][k]=.98*odds[j][k]+clamp(w[k]-other,-.3,.5);
            }
            if(t%16==15) {
                int next=1<<mode(w);
                for(int k=0;k<3;k++) {
                    int used=0;
                    for(int i=0;i<d;i++) if(i!=j) used+=mask[i]>>k&1;
                    double prior=log((used+.8)/(d-used));
                    if(prior+odds[j][k]>-2.) next|=1<<k;
                }
                mask[j]=next;
            }
            for(int k=0;k<3;k++) if(!(mask[j]>>k&1)) w[k]=-numeric_limits<double>::infinity();
            relative_weights(w);
            norm(w);p[j]=w;
            tuple=tuple*3+mode(w);
        }
        for(int j=0;j<d;j++) for(int k=0;k<3;k++) {
            ar[k].add(lag[j],x[j],p[j][k]);
            res[k].update(error[j][k],p[j][k]);
        }
        lag=x;
        out.put(t,tuple);
    }
}
inline void graph(int id,const Input &a,Output &out) {
    Normalizer N;
    constexpr double noise=.6;
    Vec p{.2,.6,.2},v{1.,1.,1.},lag{},fitted{},factor_den{};
    Mat factors{{{.56,.52,.45},{.05,.05,-.05},{.6,-.65,.42}}};
    Mat demix{{{1.,0.,0.},{0.,1.,0.},{0.,0.,1.}}};
    Mat edges{{{-.3,.46,-.32},{0.,0.,0.},{.52,.51,.51}}};
    array<array<Flow,3>,3> flows{};
    array<array<Running,3>,3> residual{};
    for(int k=0;k<3;k++) for(int j=0;j<3;j++) {
        residual[k][j]={12.,0.,.3+.6*((k+j)%3)};
        flows[k][j].w=.15*(k-1);
    }
    const Mat sticky=chain(stay(a.config));
    for(int t=0;t<a.n;t++) {
        Vec x=N.next(a,t),q=predict(p,sticky),z=x;
        const int d=min(3,a.d);
        if(id==37 || id==38)
            for(int j=0;j<d;j++) z[j]=clamp(x[j]/sqrt(v[j]),-6.,6.);
        if(id==41) for(int j=0;j<d;j++) {
            z[j]=0.;
            for(int l=0;l<d;l++) z[j]+=demix[j][l]*asinh(x[l]);
        }
        Mat errors{};
        for(int k=0;k<3;k++) {
            auto &r=edges[k];
            double log_likelihood=0.;
            if(id==39) {
                double b2=0.,prod=0.,x2=0.;
                for(int j=0;j<d;j++) {
                    b2+=sq(factors[k][j]); prod+=x[j]*factors[k][j];x2+=x[j]*x[j];
                }
                factor_den[k]=b2+noise;
                fitted[k]=prod/factor_den[k];
                log_likelihood=-.5*(max(0.,x2-prod*fitted[k])/noise+log(factor_den[k]));
            } else if(id==29 || id==41) {
                for(int j=0;j<d;j++) {
                    auto &s=residual[k][j];
                    double y=z[j];
                    if(id==29) {
                        y-=.2*(k-1)*lag[j]+(j>0?r[j]*tanh(x[j-1]):0.);
                        log_likelihood+=log(flows[k][j].jac(y));
                        errors[k][j]=y;
                        y=flows[k][j].forward(y);
                    }
                    log_likelihood+=log_gauss(y-s.m,s.v);
                    if(id==41) errors[k][j]=y;
                }
            } else {
                const double r01=r[0],r02=r[1],r12=r[2];
                if(id==38) {
                    int j=k%3,m=(j+1)%3,l=(j+2)%3;
                    double u=(z[m]-r01*z[j])/sqrt(1.-r01*r01);
                    double w=(z[l]-r02*z[j])/sqrt(1.-r02*r02);
                    double penalty=(u*u-2.*r12*u*w+w*w)/(1.-r12*r12)-sq(z[m])-sq(z[l]);
                    log_likelihood=-.5*(penalty+log((1.-r01*r01)*(1.-r02*r02)*(1.-r12*r12)));
                } else {
                    double d0=1.-r12*r12,d1=1.-r02*r02,d2=1.-r01*r01;
                    double det=1.+2.*r01*r02*r12-r01*r01-r02*r02-r12*r12;
                    double p01=r02*r12-r01,p02=r01*r12-r02,p12=r01*r02-r12;
                    if(id==30) {
                        auto shrink=[](double w){return copysign(max(0.,abs(w)-.055),w);};
                        p01=shrink(p01);p02=shrink(p02);p12=shrink(p12);
                        double invdet=d0*d1*d2+2.*p01*p02*p12-d0*p12*p12-d1*p02*p02-d2*p01*p01;
                        log_likelihood=.5*(log(max(.0001,invdet))-3.*log(det));
                    } else log_likelihood=-.5*log(det);
                    double form=d0*sq(z[0])+d1*sq(z[1])+d2*sq(z[2])+2.*(p01*z[0]*z[1]+p02*z[0]*z[2]+p12*z[1]*z[2]);
                    log_likelihood-=.5*form/det;
                }
            }
            q[k]=log(q[k])+log_likelihood;
        }
        relative_weights(q);
        norm(q);p=q;
        Vec psi{};
        for(int k=0;k<3;k++) {
            auto &r=edges[k];
            double lr=.018*p[k];
            if(id==39) {
                for(int j=0;j<d;j++) {
                    double &loading=factors[k][j];
                    const double gradient=fitted[k]*(x[j]-fitted[k]*loading)/noise-loading/factor_den[k];
                    loading=clamp(loading+lr*gradient,-3.,3.);
                }
            } else if(id==29 || id==41) {
                for(int j=0;j<d;j++) {
                    auto &s=residual[k][j];
                    double y=errors[k][j];
                    if(id==29) {
                        auto &f=flows[k][j];
                        double value=f.forward(y),score=(s.m-value)/s.v;
                        if(j>0) r[j]=clamp(r[j]-lr*limit(f.input_score(y,score))*tanh(x[j-1]),-1.,1.);
                        f.train(y,score,p[k]);
                        y=value;
                    } else psi[j]+=p[k]*(y-s.m)/s.v;
                    s.update(y,p[k]);
                }
            } else if(id==38) {
                int j=k%3,m=(j+1)%3,l=(j+2)%3;
                double u=(z[m]-r[0]*z[j])/sqrt(1.-r[0]*r[0]);
                double w=(z[l]-r[1]*z[j])/sqrt(1.-r[1]*r[1]);
                Vec raw{z[j]*z[m],z[j]*z[l],u*w};
                for(int i=0;i<3;i++) r[i]=clamp(r[i]+lr*(raw[i]-r[i]),-.9,.9);
            } else {
                Vec raw{z[0]*z[1],z[0]*z[2],z[1]*z[2]};
                Vec next=r;
                for(int j=0;j<3;j++) next[j]=clamp(r[j]+lr*(raw[j]-r[j]),-.9,.9);
                double det=1.+2.*next[0]*next[1]*next[2]-sq(next[0])-sq(next[1])-sq(next[2]);
                if(det>.09) r=next;
            }
        }
        if(id==41) {
            Mat W=demix;
            for(int j=0;j<d;j++) for(int m=0;m<d;m++) {
                double grad=W[j][m];
                for(int l=0;l<d;l++) grad-=psi[j]*z[l]*W[l][m];
                demix[j][m]=clamp(W[j][m]+.002*limit(grad),-2.,2.);
            }
        }
        for(int j=0;j<d;j++) v[j]=.03+.9*v[j]+.07*x[j]*x[j];
        lag=x;
        out.put(t,mode(p));
    }
}

inline void tensor_memory(int id,const Input &a,Output &out) {
    Scale sx;
    Mat joint{};
    for(auto &r:joint) r.fill(1./9.);
    array<Vec,121> counts{};
    array<double,121> mass{};
    Vec p{.33,.34,.33};
    const Mat init=chain(stay(a.config));
    int ctx=0;
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t));
        Vec l{gauss(x,.18),gauss(x,.88),gauss(x,3.)};
        if(id==42) {
            Mat q{};
            array<Mat,3> path{};
            double sum=0.;
            for(int i=0;i<3;i++) for(int j=0;j<3;j++) {
                int row=3*i+j;
                for(int k=0;k<3;k++) {
                    double prior=15.*init[j][k]+2.*init[i][k];
                    double w=joint[i][j]*l[k]*(counts[row][k]+prior)/(17.+mass[row]);
                    path[i][j][k]=w;
                    q[j][k]+=w;
                    sum+=w;
                }
            }
            p={};
            for(int i=0;i<3;i++) for(int j=0;j<3;j++) {
                joint[i][j]=q[i][j]/sum;
                p[j]+=joint[i][j];
                for(int k=0;k<3;k++) {
                    counts[3*i+j][k]+=path[i][j][k]/sum;
                    mass[3*i+j]+=path[i][j][k]/sum;
                }
            }
        } else {
            const int maxlen=min(t,4);
            int power=1,offset=0;
            Vec q=predict(p,init);
            for(int h=1;h<=maxlen;h++) {
                offset+=power;power*=3;
                int row=offset+ctx%power;
                double n=mass[row];
                if(n<12.) break;
                double divergence=0.;
                Vec proposal{};
                for(int j=0;j<3;j++) {
                    proposal[j]=(counts[row][j]+5.*q[j])/(n+5.);
                    divergence+=proposal[j]*log(proposal[j]/q[j]);
                }
                if(n*divergence<log(1.+n)) break;
                q=proposal;
            }
            for(int k=0;k<3;k++) q[k]*=l[k];
            norm(q);p=q;
            power=1;offset=0;
            for(int h=1;h<=maxlen;h++) {
                offset+=power;power*=3;
                int row=offset+ctx%power;
                mass[row]++;
                for(int j=0;j<3;j++) counts[row][j]+=p[j];
            }
            ctx=(ctx*3+mode(p))%81;
        }
        out.put(t,mode(p));
    }
}
inline void clones(const Input &a,Output &out) {
    Scale sx;
    double cut=array{.32,.65,1.05}[a.config];
    array<array<double,6>,6> A{};
    array<double,6> p{},sums{};
    p.fill(1./6.);
    for(int i=0;i<6;i++) for(int k=0;k<6;k++) {
        A[i][k]=.15+double((i/2==k%2 || (i==k)))+.7*(i==k)+.35*(i%2==k%2);
        sums[i]+=A[i][k];
    }
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t));
        int lo=2*int((x>=-cut)+(x>cut));
        array<double,6> q{};
        for(int i=0;i<6;i++) for(int k=lo;k<lo+2;k++) q[k]+=p[i]*A[i][k]/sums[i];
        double z=q[lo]+q[lo+1];
        for(int i=0;i<6;i++) {
            double prior=p[i]/(sums[i]*z);
            for(int k=lo;k<lo+2;k++) {
                double w=prior*A[i][k];
                A[i][k]+=w;sums[i]+=w;
            }
        }
        norm(q);p=q;
        out.put(t,mode(p));
    }
}
inline void causal_states(const Input &a,Output &out) {
    constexpr int L=6;
    array<array<int,2>,128> counts{};
    array<int,128> labels{};
    int word=0;
    Scale sx;
    for(int t=0;t<a.n;t++) {
        int symbol=sx.step(a(t))>0.;
        for(int depth=0;depth<=min(t,L);depth++) {
            int mask=1<<depth;
            counts[mask+(word&(mask-1))][symbol]++;
        }
        word=(2*word+symbol)%64;
        if(t%32==31) {
            array<int,256> reps{};
            reps[0]=1;
            int N=1;
            double bound=array{4.,6.,10.}[a.config];
            for(int i=2;i<128;i++) {
                auto c=counts[i];
                int n=c[0]+c[1],parent=i-(1<<(bit_width(unsigned(i))-2))-
                    ((i>>(bit_width(unsigned(i))-2))&1)*(1<<(bit_width(unsigned(i))-2));
                int inherited=labels[parent];
                if(n<6) {labels[i]=inherited;continue;}
                auto distance=[&](int r) {
                    auto b=counts[r];
                    int m=b[0]+b[1];
                    double p=(c[1]+.5)/(n+1.),q=(b[1]+.5)/(m+1.);
                    double avg=(c[1]+b[1]+1.)/(m+n+2.);
                    return sq(p-q)/(avg*(1.-avg)*(1./n+1./m));
                };
                int best=inherited;
                double value=distance(reps[best]);
                if(value>bound) for(int j=0;j<N;j++) {
                    double z=distance(reps[j]);
                    if(z<value) {best=j; value=z;}
                }
                if(value>bound) {best=N++;reps[best]=i;}
                labels[i]=best;
            }
            for(int pass=0;pass<L;pass++) {
                const auto previous=labels;
                array<array<int,2>,256> targets{};
                array<int,256> alternative{};
                for(auto &z:targets) z.fill(-1);
                int initial=N;
                for(int i=64;i<128;i++) if(counts[i][0]+counts[i][1]>=6) {
                    int r=previous[i];
                    const int next=64+(i*2)%64;
                    const array<int,2> pair{previous[next],previous[next+1]};
                    while(targets[r][0]>=0 && targets[r]!=pair) {
                        if(!alternative[r]) {
                            alternative[r]=N;
                            reps[N++]=i;
                        }
                        r=alternative[r];
                    }
                    targets[r]=pair;
                    labels[i]=r;
                }
                if(initial==N) break;
            }
            for(int i=64;i<128;i++) labels[i]=reps[labels[i]];
        }
        out.put(t,labels[64+word]);
    }
}
inline void topology(const Input &a,Output &out) {
    struct Path { int at=0; double evidence=0.; int count[2][2]{}; };
    array<Path,17> models{};
    Scale sx;
    const double beta=array{.25,.5,1.}[a.config];
    for(int t=0;t<a.n;t++) {
        int b=sx.step(a(t))>0;
        int choice=0;
        for(int m=0;m<17;m++) {
            auto &top=models[m];
            auto &r=top.count[top.at];
            top.evidence+=log((r[b]+beta)/(r[0]+r[1]+2.*beta));
            r[b]++;
            if(m) top.at=((m-1)>>(2*top.at+b))&1;
            if(top.evidence-(m?log(16.):0.)>models[choice].evidence-(choice?log(16.):0.)) choice=m;
        }
        out.put(t,2*choice+models[choice].at);
    }
}
inline void harmonic(const Input &a,Output &out) {
    const Mat tr=chain(stay(a.config));
    Vec p{.3,.4,.3},sn{},cs{1.,1.,1.},ds{},dc{};
    array<Running,3> errs{};
    Vec freq{8.,24.,72.};
    for(int k=0;k<3;k++) {
        ds[k]=sin(2*pi/freq[k]); dc[k]=cos(2*pi/freq[k]);
        errs[k]={16.,0.,1.};
    }
    Vec S{},C{};
    Scale sx;
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t));
        Vec q=predict(p,tr),res{};
        for(int k=0;k<3;k++) {
            res[k]=x-(S[k]*sn[k]+C[k]*cs[k]);
            q[k]=log(q[k])+log_gauss(res[k],errs[k].v);
        }
        relative_weights(q);
        norm(q);p=q;
        for(int k=0;k<3;k++) {
            double eta=.11*p[k]*res[k];
            S[k]+=eta*sn[k];C[k]+=eta*cs[k];
            errs[k].update(res[k],p[k]);
            double s=sn[k]*dc[k]+cs[k]*ds[k];
            cs[k]=cs[k]*dc[k]-sn[k]*ds[k];sn[k]=s;
        }
        out.put(t,mode(p));
    }
}

inline void semi(int id,const Input &a,Output &out) {
    constexpr int L=24;
    const int width=id==47?1:array{4,6,8}[a.config];
    array<array<double,L>,3> ages{},prior{},hazard{};
    array<array<Vec,L>,3> basis{};
    array<Running,3> err;
    array<array<Running,3>,3> moments;
    Mat coeff{};
    array<Mat,3> covariance{};
    for(int k=0;k<3;k++) {
        err[k]={15.,0.,.23+.82*k};
        for(int j=0;j<3;j++) {
            coeff[k][j]=.22*(k-1);
            covariance[k][j][j]=.16;
            moments[k][j]={15.,.11*(k-1),.2+.65*k};
        }
        double length=(3.+3.*k)*(1.+a.config*.45);
        for(int age=0;age<L;age++) {
            hazard[k][age]=age==L-1?1.:1.-exp(-(2.*age+1.)/(length*length));
            for(int j=0;j<3;j++) basis[k][age][j]=exp(-.5*sq(age/length-j*.6)/.17);
        }
    }
    Scale sx;
    Vec block{};
    int label=-1;
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t));
        int b=t%width;
        if(!b) block={};
        if(width>1) for(int j=0;j<3;j++) block[j]+=x*cos(pi*j*(b+.5)/width)*sqrt((j?2.:1.)/width);
        if(b+1<width) {out.put(t,label);continue;}
        prior={};
        if(t+1==width) for(int k=0;k<3;k++) prior[k][0]=1./3.;
        else for(int k=0;k<3;k++) {
            double change=0.;
            for(int r=0;r<L;r++) {
                if(r+1<L) prior[k][r+1]=ages[k][r]*(1.-hazard[k][r]);
                change+=ages[k][r]*hazard[k][r];
            }
            prior[(k+1)%3][0]+=.5*change;
            prior[(k+2)%3][0]+=.5*change;
        }
        Vec p{};
        double high=-numeric_limits<double>::infinity();
        for(int k=0;k<3;k++) {
            double log_likelihood=0.;
            if(id==48) for(int j=0;j<3;j++)
                log_likelihood+=log_gauss(block[j]-moments[k][j].m,moments[k][j].v);
            for(int r=0;r<L;r++) {
                if(prior[k][r]==0.) {ages[k][r]=-numeric_limits<double>::infinity();continue;}
                if(id==47) {
                    const auto &h=basis[k][r];
                    double y=inner_product(h.begin(),h.end(),coeff[k].begin(),0.);
                    double v=err[k].v;
                    for(int j=0;j<3;j++) v+=h[j]*inner_product(h.begin(),h.end(),covariance[k][j].begin(),0.);
                    log_likelihood=log_gauss(x-y,max(.005,v));
                }
                ages[k][r]=log(prior[k][r])+log_likelihood;
                high=max(high,ages[k][r]);
            }
        }
        for(int k=0;k<3;k++) for(double &prob:ages[k]) {
            prob=exp(prob-high);
            p[k]+=prob;
        }
        const double total=accumulate(p.begin(),p.end(),0.);
        label=mode(p);
        for(int k=0;k<3;k++) {
            p[k]/=total;
            for(double &prob:ages[k]) prob/=total;
            if(id==48) {
                for(int j=0;j<3;j++) moments[k][j].update(block[j],p[k]);
            } else if(p[k]>1.e-10) {
                const auto &h=basis[k][mode(ages[k])];
                double res=x-inner_product(h.begin(),h.end(),coeff[k].begin(),0.);
                Vec v{};
                for(int j=0;j<3;j++) v[j]=inner_product(h.begin(),h.end(),covariance[k][j].begin(),0.);
                double V=err[k].v/p[k]+inner_product(h.begin(),h.end(),v.begin(),0.);
                for(int j=0;j<3;j++) {
                    coeff[k][j]+=v[j]*res/V;
                    for(int l=0;l<3;l++) covariance[k][j][l]-=v[j]*v[l]/V;
                }
                err[k].update(res,p[k]);
            }
        }
        out.put(t,label);
    }
}
inline void curve_hdp(const Input &a,Output &out) {
    struct Cluster {
        array<AR,3> dyn;
        array<Student,3> coeff;
        double prior=0;
    };
    vector<Cluster> groups(1);
    vector<vector<double>> trans(1,vector<double>(1));
    vector<double> scores;
    vector<int> shifts;
    int last=-1;
    Vec prev{};
    double sum=0.;
    const int B=array{5,8,12}[a.config];
    array<double,12> buf{};
    Scale sx;
    mt19937_64 rng(a.seed);
    for(int t=0;t<a.n;t++) {
        buf[t%B]=sx.step(a(t));
        if(t%B+1<B) {out.put(t,last);continue;}
        Mat obs{};
        for(int w=0;w<3;w++) for(int i=0;i<B;i++) {
            double y=buf[i];
            obs[w][0]+=y/sqrt(double(B));
            obs[w][1]+=y*cos(2*pi*(i+w-1)/B)*sqrt(2./B);
            obs[w][2]+=y*sin(2*pi*(i+w-1)/B)*sqrt(2./B);
        }
        const int K=int(groups.size())-1;
        double high=-numeric_limits<double>::infinity();
        const int active=K+(K<max_modes);
        scores.resize(active);shifts.resize(active);
        for(int k=0;k<active;k++) {
            auto &g=groups[k];
            double base=2.*(k==K?1.:g.prior)/(sum+1.);
            double transition=base+(last<0?0.:trans[last][k])+(last==k?3.:0.);
            Vec align{};
            for(int w=0;w<3;w++) {
                align[w]=w==1?0.:-1.;
                for(int j=0;j<3;j++) align[w]+=g.coeff[j].logp(obs[w][j]-g.dyn[j].mu(prev[j]));
            }
            shifts[k]=mode(align);
            double best=align[shifts[k]],s=0.;
            for(double z:align) s+=exp(z-best);
            scores[k]=log(transition)+best+log(s);
            high=max(high,scores[k]);
        }
        for(double &p:scores) p=exp(p-high);
        const int selected=draw(scores,rng);
        if(selected==K) {
            groups.emplace_back();
            trans.emplace_back(K+1,0.);
            for(auto &r:trans) r.push_back(0.);
        }
        Cluster &g=groups[selected];
        double share=2.*g.prior/(sum+1.);
        if(selected==K || generate_canonical<double,53>(rng)*(share+trans[last][selected]+(last==selected?3.:0.))<share) {
            g.prior++;sum++;
        }
        if(last>=0) trans[last][selected]++;
        const auto &y=obs[shifts[selected]];
        for(int j=0;j<3;j++) {
            g.coeff[j].add(y[j]-g.dyn[j].mu(prev[j]));
            g.dyn[j].add(prev[j],y[j],1.);
        }
        prev=y;last=selected;
        out.put(t,last);
    }
}
inline void rhine(const Input &a,Output &out) {
    constexpr int M=24;
    using Row=array<double,M>;
    using Kernel=array<Row,M>;
    array<array<double,6>,M> points{};
    Kernel K{},U{};
    Row degree{};
    array<int,M> cluster{};
    const double bw=array{.4,.85,1.5}[a.config];
    auto log_kernel=[&](const auto &x,const auto &y) {
        double d=0.;
        for(int i=0;i<6;i++) d+=sq(x[i]-y[i]);
        return -.5*d/bw;
    };
    Normalizer N;
    Vec m{},v{};
    int count=1;
    for(int t=0;t<a.n;t++) {
        auto x=N.next(a,t);
        array<double,6> f{};
        for(int j=0;j<3;j++) {
            m[j]+=.16*(x[j]-m[j]);v[j]+=.16*(sq(x[j])-v[j]);
            f[j]=m[j];f[j+3]=sqrt(v[j]);
        }
        if(t<64) {
            if(t>=16&&t%2) points[(t-17)/2]=f;
            if(t!=63) {out.put(t,-1);continue;}
            for(int i=0;i<M;i++) {
                U[i][i]=1.;
                for(int j=0;j<M;j++) degree[i]+=(K[i][j]=exp(log_kernel(points[i],points[j])));
            }
            for(int i=0;i<M;i++) for(int j=0;j<M;j++) K[i][j]/=sqrt(degree[i]*degree[j]);
            for(int sweep=0;sweep<10;sweep++) for(int i=0;i<M;i++) for(int j=0;j<i;j++) {
                if(abs(K[i][j])<1.e-8) continue;
                double theta=.5*atan2(2*K[i][j],K[i][i]-K[j][j]);
                double c=cos(theta),s=sin(theta);
                auto rotate=[&](double &v1,double &v2){
                    double x1=c*v1+s*v2;
                    v2=c*v2-s*v1;v1=x1;
                };
                for(int n=0;n<M;n++) {
                    rotate(K[n][i],K[n][j]);
                    rotate(U[n][i],U[n][j]);
                }
                for(int n=0;n<M;n++) rotate(K[i][n],K[j][n]);
            }
            array<int,M> order{};
            iota(order.begin(),order.end(),0);
            sort(order.begin(),order.end(),[&](int i,int j){return K[i][i]>K[j][j];});
            double gap=0.;
            for(int n=2;n<=6;n++) {
                double delta=K[order[n-1]][order[n-1]]-K[order[n]][order[n]];
                if(delta>gap){gap=delta;count=n;}
            }
            array<Row,6> centers{};
            for(int k=0;k<count;k++) centers[k]=U[k*M/count];
            for(int it=0;it<10;it++) {
                array<Row,6> C{};
                array<int,6> sizes{};
                for(int i=0;i<M;i++) {
                    int best=0;double score=1.e30;
                    for(int k=0;k<count;k++) {
                        double cost=0.;
                        for(int j=0;j<count;j++) cost+=sq(U[i][order[j]]-centers[k][order[j]]);
                        if(cost<score) {score=cost;best=k;}
                    }
                    cluster[i]=best;sizes[best]++;
                    for(int j=0;j<count;j++) C[best][order[j]]+=U[i][order[j]];
                }
                for(int k=0;k<count;k++) if(sizes[k]) for(int j=0;j<count;j++)
                    centers[k][order[j]]=C[k][order[j]]/sizes[k];
            }
        }
        array<double,6> p{};
        Row weights{};
        for(int j=0;j<M;j++) weights[j]=log_kernel(f,points[j]);
        relative_weights(weights);
        for(int j=0;j<M;j++) p[cluster[j]]+=weights[j]/degree[j];
        out.put(t,mode(p));
    }
}

inline bool hawkes(const Input &a,Output &out) {
    if(a.d!=1) return false;
    const Mat tr=chain(stay(a.config));
    Vec p{.3,.4,.3},trace{};
    const Vec mu{.27,.72,1.42},alpha{.07,.42,2.1},beta{.35,.95,2.6};
    double unit=0.;
    for(int t=0;t<a.n;t++) {
        const double dt=a(t);
        if(!isfinite(dt) || dt<=0.) return false;
        if(t<32) {
            unit+=(dt-unit)/(t+1.);
            out.put(t,-1);
            continue;
        }
        Vec q=predict(p,tr);
        double h=dt/unit;
        for(int k=0;k<3;k++) {
            const double loss=-expm1(-beta[k]*h);
            const double compensator=(k?(mu[k]-mu[0])*h:0.)+trace[k]*loss/beta[k];
            trace[k]*=1.-loss;
            q[k]=log(q[k])+log(mu[k]+trace[k])-compensator;
            trace[k]+=alpha[k];
        }
        relative_weights(q);
        norm(q);p=q;
        out.put(t,mode(p));
    }
    return true;
}
}

inline bool latent(int id,const Input &a,Output &out) {
    using namespace latent_filter;
    if(id<1 || id>52 || a.d<1 || a.config<0 || a.config>2) return false;
    if(a.d<3 && (id==13||id==16||id==17||id==22||id==23||id==26||id==29||
                 id==30||(id>=36 && id<=41))) return false;
    switch(id) {
        case 1:case 2:case 3:case 4:case 5:case 12:case 14:case 16:case 44:case 45:
            franchise(id,a,out);break;
        case 6:case 7:case 15:case 17:case 18:case 19:case 20:case 21:case 24:case 25:
        case 33:case 34:case 36:scalar(id,a,out);break;
        case 8:volatility(a,out);break;
        case 9:case 10:case 11:factors(id,a,out);break;
        case 13:beta_ar(a,out);break;
        case 22:case 23:case 40:hierarchy(id,a,out);break;
        case 26:rhine(a,out);break;
        case 27:gate_rnn(a,out);break;
        case 28:return hawkes(a,out);
        case 29:case 30:case 37:case 38:case 39:case 41:graph(id,a,out);break;
        case 31:case 32:threshold(id,a,out);break;
        case 35:endogenous(a,out);break;
        case 42:case 43:tensor_memory(id,a,out);break;
        case 46:harmonic(a,out);break;
        case 47:case 48:semi(id,a,out);break;
        case 49:curve_hdp(a,out);break;
        case 50:clones(a,out);break;
        case 51:causal_states(a,out);break;
        case 52:topology(a,out);break;
    }
    return true;
}

inline std::map<int,std::string> latent_methods() {
    return {
        {1,"A sticky hierarchical Dirichlet process tracks shared table counts, draws states sequentially and scores observations with a Student’s t predictive distribution."},
        {2,"The adaptation samples one HDP path for completed batches and applies inverse-quadratic weights to the Student’s t updates."},
        {3,"A separate beta-Bernoulli decision governs persistence before the filter samples a transition from the HDP."},
        {4,"A state-specific logistic gate takes the absolute lagged return and updates its coefficients online by gradient descent."},
        {5,"An HDP prior governs destinations, while beta-Bernoulli hazards govern exits and exclude the current state from the next destination."},
        {6,"Three AR(1) regressions use recursive updates weighted by filtered state probabilities and a fixed transition matrix."},
        {7,"The filter evaluates three parallel GARCH(1,1) variance recursions and updates the regime probabilities through a Markov chain."},
        {8,"A bootstrap particle filter models log variance as an AR(1) process with a regime-specific mean and systematic resampling."},
        {9,"The binomial MSM filter evaluates all 8, 16 or 32 joint configurations and reports the most probable one."},
        {10,"A two-level hierarchical HMM sums the filtered probabilities of the volatility substates within each trend."},
        {11,"Two independent binary Markov chains define a joint state that the filter evaluates exactly over all combinations."},
        {12,"The truncated HDP discounts prior transition mass according to the squared distance between state emission means."},
        {13,"A truncated beta-Bernoulli approximation uses three shared autoregressions and recursive scores to select an active subset for each series."},
        {14,"A single HDP path selects a recursively fitted linear model for a scalar Kalman update."},
        {15,"The online HMM uses a monotone residual tanh transformation per state and includes its exact Jacobian in the likelihood."},
        {16,"The HDP uses separate monotone flows for each channel and a shared Student’s t emission model within each state."},
        {17,"This reduced Student’s t model combines a linear spline for location, a log-linear scale model and logistic transitions."},
        {18,"Interacting scalar Kalman filters use softmax transition probabilities that depend on the continuous state."},
        {19,"Three scalar tanh dynamics use extended Kalman updates and local gradients."},
        {20,"A recurrent exit hazard governs a joint distribution over regime and age, with an extended Kalman filter for the continuous state."},
        {21,"This compact model combines a recurrent unit per mode with a continuous Gaussian state and local linearization."},
        {22,"A weighted graph of lagged relationships links two modes per instrument, with joint filtering over all eight configurations."},
        {23,"The filter tracks 16 joint configurations and reports the marginal state of the binary parent, whose previous value conditions the child transitions."},
        {24,"The filter uses Ornstein-Uhlenbeck dynamics with regime-specific mean reversion and a Markov transition law for regularly spaced samples."},
        {25,"Three single-unit Elman networks train one step at a time, with Markov filtering of their prediction errors."},
        {26,"The adaptation uses a Gaussian kernel and an eigengap criterion for spectral clustering, then assigns new points by weighted votes."},
        {27,"A logistic recurrent gate mixes the current state with a softmax distribution, and a straight-through gradient updates the discrete choice."},
        {28,"Three exponentially decaying Hawkes intensities use strictly positive waiting times, with Markov switching at event times."},
        {29,"A triangular residual flow conditions on lagged values and includes the exact Jacobian of the transformation."},
        {30,"The TAGM approximation derives a sparse Gaussian precision matrix from recursive state-specific correlations using soft thresholding."},
        {31,"Two autoregressive regimes share a threshold selected online from discounted squared prediction errors at a lag of 1, 2 or 4 steps."},
        {32,"Paired autoregressions track separate switching rules for each candidate band and select the center online."},
        {33,"The Gaussian AR(1) mixture weights components by their stationary marginal densities at the previous observation."},
        {34,"The predictive log-likelihood score updates logistic persistence probabilities alongside recursive autoregressions."},
        {35,"A binary switching model uses correlated Gaussian shocks and conditional probabilities from the normal distribution."},
        {36,"A Gaussian regression uses one lagged external predictor, and logistic transition probabilities depend on another lagged series."},
        {37,"Marginal GARCH variance estimates feed state-specific correlations updated with posterior regime weights."},
        {38,"A three-variable Gaussian vine uses a regime-specific root and recursively updated conditional correlations."},
        {39,"A Gaussian factor model updates regime-specific loadings with the gradient of the marginal log likelihood."},
        {40,"Three binary chains use coupled logistic transitions and a joint filter over all eight configurations."},
        {41,"A fixed inverse hyperbolic sine transformation precedes natural-gradient updates to a demixing matrix and state-specific source distributions."},
        {42,"A full second-order transition tensor uses lag-specific Dirichlet regularization and fractional posterior counts."},
        {43,"A penalized Kullback–Leibler divergence criterion extends the context along the filtered sequence of dominant states."},
        {44,"A sequential HDP boosts prior transition mass inside each block and reports the individual state."},
        {45,"The approximation uses a symmetric graph with shared edge counts and gamma pseudocounts, allowing up to 48 states."},
        {46,"A three-frequency HMM updates sine and cosine coefficients recursively using filtered regime probabilities."},
        {47,"A rank-three Gaussian process uses radial basis functions, a discrete Weibull exit hazard and the most probable phase for learning."},
        {48,"The filter uses three discrete cosine coefficients per completed window and discretized Weibull durations."},
        {49,"A dynamic HDP uses three Fourier coefficients, autoregressive amplitude estimates and a weighted sum over three discrete alignments."},
        {50,"Six hidden states emit three deterministic symbols, with two clones per symbol and fractional updates to transition counts."},
        {51,"The algorithm compares symbol proportions in binary suffixes and splits classes by their successor states."},
        {52,"The filter accumulates beta-Bernoulli evidence for binary unifilar automata and selects the highest-scoring topology online."}
    };
}
