#pragma once
#include "latent.hpp"

namespace regime_network {

using namespace std;
using latent_filter::Vec;
using latent_filter::Mat;
using latent_filter::Normalizer;
using latent_filter::Scale;
using latent_filter::sq;
using latent_filter::mode;
using latent_filter::pi;
using latent_filter::limit;
using latent_filter::norm;

template<size_t N> using A=array<double,N>;
template<size_t N> inline double dot(const A<N> &x,const A<N> &y) {
    return inner_product(x.begin(),x.end(),y.begin(),0.);
}
template<size_t N> inline void unit(A<N> &x) {
    double s=sqrt(max(1.e-20,dot(x,x)));
    for(double &v:x) v/=s;
}
template<size_t N> inline double dist(const A<N> &x,const A<N> &y) {
    double z=0.;
    for(size_t j=0;j<N;j++) z+=sq(x[j]-y[j]);
    return z;
}
inline Vec mult(const Mat &A,const Vec &x) {
    return {dot(A[0],x),dot(A[1],x),dot(A[2],x)};
}
inline void covariance(Mat &A,Vec &mean,Vec x,double alpha) {
    for(int i=0;i<3;i++) {
        x[i]-=mean[i];
        mean[i]+=alpha*x[i];
    }
    for(int i=0;i<3;i++) for(int j=0;j<3;j++) A[i][j]+=alpha*((1.-alpha)*x[i]*x[j]-A[i][j]);
}
inline Vec rank_two_lead(const Mat &M) {
    const double trace=M[0][0]+M[1][1]+M[2][2];
    double frob=0.;
    for(const auto &row:M)frob+=dot(row,row);
    const double gap=sqrt(max(0.,2.*frob-trace*trace));
    const double second=gap>1.e-7*trace?.5*(trace-gap):0.;
    Vec best{};
    for(int i=0;i<3;i++) {
        Vec v=mult(M,M[i]);
        for(int j=0;j<3;j++)v[j]-=second*M[i][j];
        if(dot(v,v)>dot(best,best))best=v;
    }
    const double length=sqrt(dot(best,best));
    if(length>0.)for(double &v:best)v/=length;
    return best;
}
template<size_t D> struct Book {
    array<A<D>,6> centers{};
    int count=0;
    array<double,6> mass{};
    array<array<double,6>,6> transitions{};
    int last=-1;
    int index(const A<D> &x,int maximum,bool markov=false,double threshold=-1.) {
        int best=0;
        double cost=numeric_limits<double>::infinity(),near=cost;
        for(int k=0;k<count;k++) {
            double d=dist(x,centers[k]);
            near=min(near,d);
            if(markov && last>=0) d-=.2*log(1.+transitions[last][k]);
            if(d<cost) {best=k;cost=d;}
        }
        if(count<maximum && (count==0 || near>threshold)) best=count++;
        double eta=max(.012,1./(++mass[best]));
        for(size_t j=0;j<D;j++) centers[best][j]+=eta*(x[j]-centers[best][j]);
        if(last>=0) transitions[last][best]++;
        last=best;
        return best;
    }
};
inline void recurrence(int id,const Input &a,Output &out) {
    constexpr int M=56;
    using Matrix=array<A<M>,M>;
    array<Vec,M> points{};
    array<int,M> group{};
    A<64> history{};
    Scale sx;
    double threshold=0.;
    int lag=1;
    for(int t=0;t<a.n;t++) {
        history[t%64]=sx.step(a(t));
        auto delay=[&](int i){return Vec{history[i%64],history[(i-lag)%64],history[(i-2*lag)%64]};};
        if(t<63) {out.put(t,-1);continue;}
        if(t==63) {
            double best=-1.;
            Matrix d{};
            for(int step=1;step<=(id==94?4:1);step++) {
                array<int,16> counts{};
                for(int i=8;i<64;i++) {
                    int u=clamp(int(history[i]+2.),0,3);
                    int v=clamp(int(history[i-step]+2.),0,3);
                    counts[4*u+v]++;
                }
                double entropy=0.;
                for(int n:counts) if(n) entropy-=n*log(double(n)/M);
                if(entropy>best) {lag=step;best=entropy;}
            }
            array<double,M*(M-1)/2> ds{};
            int aindex=0;
            for(int i=0;i<M;i++) {
                points[i]=delay(i+8);
                for(int j=0;j<i;j++) ds[aindex++]=d[i][j]=d[j][i]=dist(points[i],points[j]);
            }
            int u=int(ds.size()*array{.025,.055,.10}[a.config]);
            nth_element(ds.begin(),ds.begin()+u,ds.end());
            threshold=max(1.e-10,ds[u]);
            if(id==93) {
                iota(group.begin(),group.end(),0);
                for(int i=0;i<M;i++) for(int j=0;j<i;j++) if(d[i][j]<=threshold && group[i]!=group[j]) {
                    int old=max(group[i],group[j]),key=min(group[i],group[j]);
                    for(int &g:group) if(g==old) g=key;
                }
            } else {
                Matrix P{},R{};
                for(int i=0;i<M;i++) {
                    for(int j=0;j<M;j++) P[i][j]=(d[i][j]<=threshold?exp(-d[i][j]/threshold):0.);
                    norm(P[i]);
                }
                for(int it=0;it<6;it++) {
                    for(int i=0;i<M;i++) {
                        R[i]={};
                        for(int j=0;j<M;j++) if(P[i][j]>1.e-8)
                            for(int l=0;l<M;l++) R[i][l]+=P[i][j]*P[j][l];
                        for(double &p:R[i]) p*=p;
                        norm(R[i]);
                    }
                    P=R;
                }
                for(int i=0;i<M;i++) group[i]=mode(P[i]);
            }
        }
        Vec x=delay(t);
        A<M> mass{};
        int ix=0;double distance=1.e30;
        for(int i=0;i<M;i++) {
            double d=dist(x,points[i]);
            if(d<distance) {ix=i;distance=d;}
            if(id==94 && d<=threshold) mass[group[i]]+=1.-.75*d/threshold;
        }
        int node=(id==94 && distance<=threshold)?mode(mass):group[ix];
        out.put(t,node);
    }
}
inline void transport(const Input &a,Output &out) {
    Scale sx;
    A<128> values{};
    Book<9> groups;
    double previous=0.,slope=0.;
    const int w=array{6,10,14}[a.config];
    int start=0,label=-1;
    for(int t=0;t<a.n;t++) {
        values[t%128]=sx.step(a(t));
        if(t>=2*w-1) {
            A<16> u{},v{};
            for(int i=0;i<w;i++) {v[i]=values[(t-i)%128];u[i]=values[(t-i-w)%128];}
            sort(u.begin(),u.begin()+w);sort(v.begin(),v.begin()+w);
            double W=0.;
            for(int i=0;i<w;i++) W+=abs(u[i]-v[i])/w;
            double delta=W-previous;
            if(label<0 || (delta<0. && slope>=0. && previous>1.8/sqrt(double(w)) && t-start>=w)) {
                start=t;
                A<9> f{};
                for(int j=0;j<9;j++) f[j]=v[(w-1)*j/8];
                label=groups.index(f,6,false,1.2);
            }
            slope=delta;previous=W;
        }
        out.put(t,label);
    }
}
inline void topology(const Input &a,Output &out) {
    Scale sx;
    Book<3> book;
    A<32> lag{};
    array<Vec,24> cloud{};
    const int n=array{8,12,16}[a.config];
    int label=-1;
    for(int t=0;t<a.n;t++) {
        lag[t%32]=sx.step(a(t));
        if(t>=n+1 && t%3==0) {
            for(int i=0;i<n;i++) cloud[i]={lag[(t-i)%32],lag[(t-i-1)%32],lag[(t-i-2)%32]};
            unsigned mask=1;
            A<24> best{};
            best.fill(1.e30);
            int k=0;
            Vec f{};
            for(int j=1;j<n;j++) {
                double d=1.e30;
                int next=0;
                for(int i=0;i<n;i++) if(!(mask>>i&1)) {
                    best[i]=min(best[i],dist(cloud[i],cloud[k]));
                    if(best[i]<d) {d=best[i];next=i;}
                }
                mask|=1u<<next;k=next;
                double length=sqrt(d);
                f[0]+=length*d/12.;f[1]+=length;f[2]=max(f[2],length);
            }
            f[0]=log1p(sqrt(f[0]));f[1]=log1p(f[1]/(n-1));f[2]=log1p(f[2]);
            label=book.index(f,4,false,.18);
        }
        out.put(t,label);
    }
}
inline void waiting(const Input &a,Output &out) {
    Normalizer N;
    Book<7> book;
    array<int,7> age{};
    A<7> waits{},features{};
    waits.fill(5.);
    for(int t=0;t<a.n;t++) {
        Vec x=N.next(a,t);
        double h=array{.85,1.12,1.42}[a.config];
        for(int j=0;j<7;j++) {
            bool hit=j<3?x[j]>h:j<6?x[j-3]<-h:dot(x,x)>4.*h*h;
            age[j]++;
            if(hit) {waits[j]+=.28*(age[j]-waits[j]);age[j]=0;}
            double mean=waits[j]+.3*age[j];
            features[j]=log(max(.001,1./mean));
        }
        out.put(t,book.index(features,5,false,3.8));
    }
}
inline void momentum(const Input &a,Output &out) {
    Scale sx;
    Book<6> book;
    Vec mu{},v{};
    for(int t=0;t<a.n;t++) {
        double x=sx.step(a(t));
        A<6> f{};
        for(int i=0;i<3;i++) {
            double eta=1./(4<<(2*i));
            double d=x-mu[i];mu[i]+=eta*d;v[i]+=eta*(d*(x-mu[i])-v[i]);
            f[i]=mu[i]/sqrt(eta);
            f[3+i]=log1p(v[i]);
        }
        out.put(t,book.index(f,3+a.config,true,1.7));
    }
}
inline void limited_var(const Input &a,Output &out) {
    Normalizer N;
    array<Mat,3> B{};
    for(int k=0;k<3;k++) for(int j=0;j<3;j++) B[k][j][j]=.58*(k-1);
    Vec lag{},cost{};
    double penalty=array{1.,4.,9.}[a.config];
    for(int t=0;t<a.n;t++) {
        auto x=N.next(a,t);
        Vec next{};
        array<Vec,3> errors{};
        double best=*min_element(cost.begin(),cost.end());
        for(int k=0;k<3;k++) {
            auto pred=mult(B[k],lag);
            for(int j=0;j<3;j++) errors[k][j]=x[j]-pred[j];
            next[k]=min(cost[k]-best,penalty)+dist(x,pred);
        }
        int selected=mode(Vec{-next[0],-next[1],-next[2]});
        double gain=.08/(1.+dot(lag,lag));
        for(int j=0;j<3;j++) for(int m=0;m<3;m++)
            B[selected][j][m]+=gain*errors[selected][j]*lag[m];
        lag=x;cost=next;
        out.put(t,selected);
    }
}

using Counts=array<A<8>,8>;
using Partition=array<int,8>;
inline Partition schur(const Counts &counts) {
    Counts transition=counts;
    for(auto &r:transition) norm(r);
    array<Vec,8> basis{};
    for(int i=0;i<8;i++) basis[i]={1.,cos(i*2.),sin(i*3.)};
    for(int it=0;it<25;it++) {
        auto z=basis;
        for(int i=0;i<8;i++) for(int j=0;j<8;j++) for(int c=0;c<3;c++)
            z[i][c]+=transition[i][j]*basis[j][c];
        for(int c=0;c<3;c++) {
            for(int j=0;j<c;j++) {
                double cross=0.;
                for(int i=0;i<8;i++) cross+=z[i][c]*z[i][j];
                for(int i=0;i<8;i++) z[i][c]-=cross*z[i][j];
            }
            double s=0.;
            for(int i=0;i<8;i++) s+=sq(z[i][c]);
            s=sqrt(max(s,1.e-20));
            for(int i=0;i<8;i++) z[i][c]/=s;
        }
        basis=z;
    }
    auto area=[&](int i,int j,int k) {
        return (basis[j][1]-basis[i][1])*(basis[k][2]-basis[i][2])-
               (basis[k][1]-basis[i][1])*(basis[j][2]-basis[i][2]);
    };
    double best=0.;
    array<int,3> v{0,1,2};
    for(int i=0;i<8;i++) for(int j=i+1;j<8;j++) for(int k=j+1;k<8;k++)
        if(abs(area(i,j,k))>abs(best)) {best=area(i,j,k);v={i,j,k};}
    Partition labels{};
    for(int i=0;i<8;i++) {
        Vec weight{};
        for(int k=0;k<3;k++) weight[k]=area(i,v[(k+1)%3],v[(k+2)%3])*best;
        labels[i]=v[mode(weight)];
    }
    return labels;
}
inline Partition bayes_merge(Counts counts,int K) {
    Partition labels{};
    iota(labels.begin(),labels.end(),0);
    for(int n=8;n>K;n--) {
        int left=-1,right=-1;
        double best=numeric_limits<double>::infinity();
        for(int i=0;i<8;i++) if(labels[i]==i) for(int j=i+1;j<8;j++) if(labels[j]==j) {
            double a=accumulate(counts[i].begin(),counts[i].end(),0.);
            double b=accumulate(counts[j].begin(),counts[j].end(),0.);
            double divergence=0.;
            for(int m=0;m<8;m++) if(labels[m]==m) {
                double x=counts[i][m],y=counts[j][m];
                double joint=(x+y)/(a+b);
                divergence+=x*log(x/(a*joint))+y*log(y/(b*joint));
            }
            if(divergence<best) {best=divergence;left=i;right=j;}
        }
        for(int j=0;j<8;j++) {
            counts[left][j]+=counts[right][j];
            counts[right][j]=0.;
            if(labels[j]==right) labels[j]=left;
        }
        for(int i=0;i<8;i++) {
            counts[i][left]+=counts[i][right];
            counts[i][right]=0.;
        }
    }
    return labels;
}
inline void microstates(int id,const Input &a,Output &out) {
    Counts counts{};
    for(auto &v:counts) v.fill(.25);
    Normalizer N;
    Partition labels{};
    Vec m{};
    int previous=-1;
    const double eta=array{.45,.2,.08}[a.config];
    for(int t=0;t<a.n;t++) {
        auto x=N.next(a,t);
        int current=0;
        for(int j=0;j<3;j++) {
            m[j]+=eta*(x[j]-m[j]);
            current|=(m[j]>0.)<<j;
        }
        if(previous>=0) counts[previous][current]++;
        if(t==63) labels=id==100?schur(counts):bayes_merge(counts,3);
        previous=current;
        out.put(t,t<63?-1:labels[current]);
    }
}
inline Mat product(const Mat &A,const Mat &B) {
    Mat C{};
    for(int i=0;i<3;i++) for(int k=0;k<3;k++) for(int j=0;j<3;j++) C[i][j]+=A[i][k]*B[k][j];
    return C;
}
inline Mat transposed(Mat X) {
    for(int i=0;i<3;i++) for(int j=0;j<i;j++) swap(X[i][j],X[j][i]);
    return X;
}
inline Mat inverse(Mat A) {
    Mat B{};
    for(int i=0;i<3;i++) {B[i][i]=1.;A[i][i]+=.1;}
    for(int k=0;k<3;k++) {
        double g=1./A[k][k];
        for(int j=0;j<3;j++) {A[k][j]*=g;B[k][j]*=g;}
        for(int i=0;i<3;i++) if(i!=k) {
            double f=A[i][k];
            for(int j=0;j<3;j++) {A[i][j]-=f*A[k][j];B[i][j]-=f*B[k][j];}
        }
    }
    return B;
}
inline void vamp(const Input &a,Output &out) {
    Mat W{{{1.,-.3,.2},{-.2,1.,-.3},{-.3,.2,1.}}};
    array<Vec,64> f{},z{},gradient{};
    auto soft=[&](const Vec &x) {
        Vec p=mult(W,x);
        latent_filter::relative_weights(p);
        norm(p);
        return p;
    };
    int lag=1<<a.config;
    Normalizer N;
    Vec mu{};
    for(int t=0;t<a.n;t++) {
        auto x=N.next(a,t);
        for(int j=0;j<3;j++) mu[j]+=.28*(x[j]-mu[j]);
        if(t<64) f[t]=mu;
        if(t<63) {out.put(t,-1);continue;}
        if(t==63) for(int step=0;step<18;step++) {
            Mat C00{},C11{},C01{};
            gradient={};
            for(int i=0;i<64;i++) {
                z[i]=soft(f[i]);
                if(i>=lag) for(int j=0;j<3;j++) for(int k=0;k<3;k++) {
                    C00[j][k]+=z[i-lag][j]*z[i-lag][k];
                    C11[j][k]+=z[i][j]*z[i][k];
                    C01[j][k]+=z[i-lag][j]*z[i][k];
                }
            }
            Mat A=inverse(C00),B=inverse(C11),R=product(product(A,C01),B),T=transposed(R);
            Mat G0=product(product(R,transposed(C01)),A);
            Mat G1=product(product(T,C01),B);
            for(int i=lag;i<64;i++) {
                Vec r=mult(R,z[i]),s=mult(T,z[i-lag]),u=mult(G0,z[i-lag]),v=mult(G1,z[i]);
                for(int j=0;j<3;j++) {
                    gradient[i-lag][j]+=2.*(r[j]-u[j]);
                    gradient[i][j]+=2.*(s[j]-v[j]);
                }
            }
            Mat dW{};
            for(int i=0;i<64;i++) {
                double u=dot(z[i],gradient[i]);
                for(int j=0;j<3;j++) for(int k=0;k<3;k++) dW[j][k]+=z[i][j]*(gradient[i][j]-u)*f[i][k];
            }
            for(int j=0;j<3;j++) for(int k=0;k<3;k++) W[j][k]+=dW[j][k];
        }
        out.put(t,mode(soft(mu)));
    }
}
inline Vec correlations(const Mat &M) {
    Vec z{};
    for(int i=0;i<3;i++) {
        int j=(i+1)%3;
        z[i]=M[i][j]/sqrt(max(1.e-18,M[i][i]*M[j][j]));
    }
    return z;
}
inline Vec snapshot(Vec x,int id) {
    if(id==103) return x;
    Mat P{};
    for(int i=0;i<3;i++) {
        int j=(i+1)%3;
        P[i][j]=P[j][i]=exp(2.*x[i]);P[i][i]=1.;
    }
    for(auto &r:P) norm(r);
    Mat W=product(P,P);
    return {dist(W[0],W[1]),dist(W[1],W[2]),dist(W[2],W[0])};
}
inline array<int,32> graph_groups(const array<Vec,32> &pool,int K) {
    array<int,32> c{},n{};
    iota(c.begin(),c.end(),0);n.fill(1);
    array<A<32>,32> d{};
    for(int i=0;i<32;i++) for(int j=0;j<i;j++) d[i][j]=d[j][i]=sqrt(dist(pool[i],pool[j]));
    for(int k=32;k>K;k--) {
        int left=0,right=1;
        double low=1.e30;
        for(int i=0;i<32;i++) if(n[i]) for(int j=0;j<i;j++) if(n[j]&&d[i][j]<low) {
            low=d[i][j];left=j;right=i;
        }
        for(int j=0;j<32;j++) {
            if(c[j]==right) c[j]=left;
            d[j][left]=d[left][j]=(d[left][j]*n[left]+d[right][j]*n[right])/(n[left]+n[right]);
        }
        n[left]+=n[right];n[right]=0;
    }
    return c;
}
inline void temporal_graph(int id,const Input &a,Output &out) {
    Normalizer N;
    Mat M{};
    Vec mean{};
    array<Vec,32> pool{};
    array<int,32> labels{};
    const double eta=array{.22,.11,.06}[a.config];
    for(int t=0;t<a.n;t++) {
        auto x=N.next(a,t);
        covariance(M,mean,x,eta);
        Vec g=snapshot(correlations(M),id);
        if(t<64 && t%2) pool[t/2]=g;
        if(t<63) {out.put(t,-1);continue;}
        if(t==63) labels=graph_groups(pool,3+a.config);
        int best=0;double distance=1.e30;
        for(int i=0;i<32;i++) {
            double d=dist(g,pool[i]);
            if(d<distance) {best=i;distance=d;}
        }
        out.put(t,labels[best]);
    }
}
inline void modal(const Input &a,Output &out) {
    Normalizer N;
    Mat M{};
    Vec mean{};
    A<8> counts{};
    Partition label{};
    const double cutoff=array{.04,.18,.33}[a.config];
    for(int t=0;t<a.n;t++) {
        covariance(M,mean,N.next(a,t),.11);
        auto r=correlations(M);
        int id=0;
        for(int j=0;j<3;j++) id|=(r[j]>cutoff)<<j;
        counts[id]++;
        if(t==63 || t%256==255) {
            double best=1.e40;
            for(unsigned modes=1;modes<256;modes++) {
                int k=popcount(modes);
                double cost=3.*k+log2(double(k))*(t+1);
                Partition next{};
                for(int i=0;i<8;i++) {
                    int d=4;
                    for(int j=0;j<8;j++) if(modes>>j&1) {
                        int f=popcount(unsigned(i^j));
                        if(f<d) {d=f;next[i]=j;}
                    }
                    cost+=counts[i]*d*log2(9.);
                }
                if(cost<best) {best=cost;label=next;}
            }
        }
        out.put(t,t<63?-1:label[id]);
    }
}
inline void attributed(const Input &a,Output &out) {
    Normalizer N;
    Mat M{};
    Vec mean{};
    array<A<6>,5> centers{};
    A<5> mass{};
    A<6> scatter{};scatter.fill(1.);
    const int K=3+a.config;
    for(int t=0;t<a.n;t++) {
        covariance(M,mean,N.next(a,t),.12);
        Vec r=correlations(M);
        A<6> obs{r[0],r[1],r[2],sqrt(M[0][0]+sq(mean[0])),sqrt(M[1][1]+sq(mean[1])),sqrt(M[2][2]+sq(mean[2]))};
        double best=1.e30; int choice=0;
        for(int i=0;i<K;i++) {
            if(!mass[i]) {choice=i;break;}
            double d=0.;
            for(int j=0;j<6;j++) d+=sq(obs[j]-centers[i][j])/(.015+scatter[j]);
            if(d<best) {best=d;choice=i;}
        }
        double lr=max(.01,1./++mass[choice]);
        for(int j=0;j<6;j++) {
            double e=obs[j]-centers[choice][j];
            centers[choice][j]+=lr*e;
            scatter[j]+=.015*(e*e-scatter[j]);
        }
        out.put(t,choice);
    }
}

inline void synchrony(const Input &a,Output &out) {
    Normalizer N;
    array<Vec,24> values{};
    const int h=3+2*a.config;
    Book<3> book;
    for(int t=0;t<a.n;t++) {
        values[t%24]=N.next(a,t);
        if(t<2*h) {out.put(t,-1);continue;}
        Vec quadrature{},real=values[(t-h)%24];
        for(int lag=-h;lag<=h;lag+=2) {
            double coefficient=2./(pi*lag);
            for(int j=0;j<3;j++) quadrature[j]+=values[(t-h-lag)%24][j]*coefficient;
        }
        for(int i=0;i<3;i++) {
            double m=1./sqrt(sq(real[i])+sq(quadrature[i])+1.e-16);
            real[i]*=m; quadrature[i]*=m;
        }
        Mat C{};
        for(int i=0;i<3;i++) for(int j=0;j<3;j++) C[i][j]=real[i]*real[j]+quadrature[i]*quadrature[j];
        Vec v=rank_two_lead(C);
        for(double a:v)if(abs(a)>1.e-12){
            if(a<0.)for(double &u:v)u=-u;
            break;
        }
        out.put(t,book.index(v,4,false,.2));
    }
}
inline void independent_components(const Input &a,Output &out) {
    Mat W{{{1.,0.,0.},{0.,1.,0.},{0.,0.,1.}}},M{};
    Vec mean{};
    array<Vec,64> examples{};
    Normalizer N;
    Book<3> groups;
    for(int t=0;t<a.n;t++) {
        auto x=N.next(a,t);
        if(t<64) examples[t]=x;
        if(t<63) {out.put(t,-1);continue;}
        if(t==63) for(int epoch=0;epoch<12;epoch++) for(auto &sample:examples) {
            auto y=mult(W,sample);
            Mat V=W;
            for(int i=0;i<3;i++) for(int j=0;j<3;j++) {
                double d=V[i][j];
                for(int k=0;k<3;k++) d-=tanh(y[i])*y[k]*V[k][j];
                W[i][j]=clamp(W[i][j]+.012*limit(d),-3.,3.);
            }
        }
        auto y=mult(W,x);
        covariance(M,mean,y,array{.17,.085,.042}[a.config]);
        out.put(t,groups.index(correlations(M),4,false,.24));
    }
}
inline void scalp(int id,const Input &a,Output &out) {
    constexpr int M=32;
    array<Vec,M> maps{},prototypes{};
    array<Mat,M> scatter{};
    array<int,M> labels{},mass{};
    A<M> energy{};
    Normalizer N;
    const int K=3+a.config;
    auto closest=[&](const Vec &x,int count) {
        double best=-1.; int ix=0;
        for(int k=0;k<count;k++) if(mass[k]) {
            double fit=sq(dot(prototypes[k],x));
            if(fit>best) {best=fit;ix=k;}
        }
        return ix;
    };
    for(int t=0;t<a.n;t++) {
        auto x=N.next(a,t);
        const double mean=x[0]==x[1] && x[1]==x[2]?x[0]:(x[0]+x[1]+x[2])/3.;
        for(auto &v:x) v-=mean;
        if(t<64) {
            if(t%2) {
                int i=t/2;
                maps[i]=prototypes[i]=x;
                unit(prototypes[i]);
                mass[i]=1;labels[i]=i;
            }
            if(t<63) {out.put(t,-1);continue;}
            if(id==109) {
                for(int step=0;step<12;step++) {
                    scatter={};
                    for(const auto &point:maps) {
                        auto &C=scatter[closest(point,K)];
                        for(int j=0;j<3;j++) for(int k=0;k<3;k++) C[j][k]+=point[j]*point[k];
                    }
                    for(int i=0;i<K;i++) {
                        const Vec direction=rank_two_lead(scatter[i]);
                        if(dot(direction,direction)>0.)prototypes[i]=direction;
                        else {
                            double worst=-1.;
                            Vec candidate{};
                            prototypes[i]={};
                            for(const auto &point:maps) {
                                double error=dot(point,point)-sq(dot(point,prototypes[closest(point,K)]));
                                if(error>worst){worst=error;candidate=point;}
                            }
                            prototypes[i]=candidate;
                            unit(prototypes[i]);
                        }
                    }
                }
            } else {
                for(int active=M;active>K;active--) {
                    energy={};
                    for(int i=0;i<M;i++) energy[labels[i]]+=sq(dot(maps[i],prototypes[labels[i]]));
                    int remove=-1;
                    for(int i=0;i<M;i++) if(mass[i] && (remove<0||energy[i]<energy[remove])) remove=i;
                    mass[remove]=0;scatter={};
                    for(int i=0;i<M;i++) {
                        if(labels[i]==remove) {
                            labels[i]=closest(maps[i],M);
                            mass[labels[i]]++;
                        }
                        auto &C=scatter[labels[i]];
                        for(int j=0;j<3;j++) for(int k=0;k<3;k++) C[j][k]+=maps[i][j]*maps[i][k];
                    }
                    for(int j=0;j<M;j++) if(mass[j]) prototypes[j]=rank_two_lead(scatter[j]);
                }
            }
        }
        int label=closest(x,id==109?K:M);
        out.put(t,label);
    }
}
}

inline bool networks(int id,const Input &a,Output &out) {
    using namespace regime_network;
    if(id<93 || id>110 || a.d<1 || a.config<0 || a.config>2) return false;
    if((id==96 || id>=99) && a.d<3) return false;
    switch(id) {
        case 93: case 94:recurrence(id,a,out);break;
        case 95:transport(a,out);break;
        case 96:waiting(a,out);break;
        case 97:regime_network::topology(a,out);break;
        case 98:momentum(a,out);break;
        case 99:limited_var(a,out);break;
        case 100:case 101:microstates(id,a,out);break;
        case 102:vamp(a,out);break;
        case 103:case 104:temporal_graph(id,a,out);break;
        case 105:modal(a,out);break;
        case 106:attributed(a,out);break;
        case 107:synchrony(a,out);break;
        case 108:independent_components(a,out);break;
        case 109:case 110:scalp(id,a,out);break;
    }
    return true;
}
inline std::map<int,std::string> network_methods() {
    return {
        {93,"This recurrence grammar uses transitive symbol replacement on 56 reference points, followed by nearest-neighbor assignment."},
        {94,"Entropy selects the lag, an empirical threshold defines connections and Markov expansion and inflation identify communities."},
        {95,"This version detects local peaks in the first Wasserstein distance (W1) and clusters quantiles from the recent window when a peak is confirmed."},
        {96,"The reduced HFS model estimates geometric event rates with exponential forgetting and clusters the updated rates online."},
        {97,"The implementation uses zero-dimensional persistence on lagged points, the L2 norm of the persistence landscape and logarithmic summaries of link lengths."},
        {98,"Exponentially weighted momentum and risk measures feed an online clustering model with a transition score between prototypes."},
        {99,"This approximation uses three online first-order vector autoregressions and a Lagrange penalty on the total variation of discrete assignments."},
        {100,"This reduced G-PCCA implementation uses orthogonal iteration on eight sign states, a maximum-area triangle and barycentric membership weights."},
        {101,"The implementation merges sign states using divergence between transition distributions weighted by transition counts from the initial window."},
        {102,"A shared softmax layer with three outputs optimizes a regularized VAMP-2 objective."},
        {103,"Average-linkage clustering uses Euclidean distances between the correlation weights of 32 initial graphs."},
        {104,"The model clusters network snapshots using distances between the distributions of two-step random walks."},
        {105,"The model searches all sets of three-node network patterns and scores the coding cost of binary edge errors over the available history."},
        {106,"This adaptation combines correlation edges and amplitude attributes in a distance weighted by within-group dispersion."},
        {107,"A delayed finite impulse response Hilbert transform produces a phase synchrony matrix of rank at most two, whose leading eigenvector feeds the clustering step."},
        {108,"Natural-gradient independent component analysis fits the initial transformation, followed by online clustering of exponentially weighted component correlations."},
        {109,"Polarity-invariant k-means estimates cluster centers from the leading directions of the initial snapshots."},
        {110,"Atomize and agglomerate hierarchical clustering removes the cluster with the lowest explained variance and reallocates each member to its closest active profile."}
    };
}
