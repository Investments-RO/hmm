#pragma once
#include "clusters.hpp"

namespace regime_temporal {
using namespace regime_clusters;

struct Gaussian {
    double mu=0,m2=0,n=0;
    void add(double x,double w=1.){
        double d=x-mu;
        n+=w;mu+=w*d/n;m2+=w*d*(x-mu);
    }
    double var()const{return max(.015,(m2+.08)/(n+.75));}
    double cost(double v)const{return .5*(log(var())+sq(v-mu)/var());}
};

struct Scope {
    struct HMM {
        Gaussian states[2];
        double switch_count[2][2]{{2.,1.},{1.,2.}};
        bool use_two=false;
        double code(const double *x,int n)const{
            if(!use_two){
                double total=0.;
                for(int i=0;i<n;++i)total+=states[0].cost(x[i]);
                return total;
            }
            double a=.5,cost=0.;
            const double p=switch_count[0][0]/(switch_count[0][0]+switch_count[0][1]);
            const double q=switch_count[1][0]/(switch_count[1][0]+switch_count[1][1]);
            for(int i=0;i<n;++i){
                const double u=states[0].cost(x[i]),v=states[1].cost(x[i]);
                const double base=min(u,v);
                const double left=a*exp(base-u),right=(1.-a)*exp(base-v);
                const double mass=max(1.e-100,left+right);
                cost+=base-log(mass);
                a=(p*left+q*right)/mass;
            }
            return cost;
        }
        void fit(const double* x,int n){
            int prev=-1;
            for(int i=0;i<n;++i){
                int k=use_two && states[0].cost(x[i])>states[1].cost(x[i]);
                states[k].add(x[i]);
                if(prev>=0)switch_count[prev][k]++;
                prev=k;
            }
        }
        static HMM estimate(const double* x,int n){
            HMM one,two;
            one.fit(x,n);
            int prev=-1;
            two.use_two=true;
            for(int i=0;i<n;++i){
                const int k=x[i]>one.states[0].mu;
                two.states[k].add(x[i]);
                if(prev>=0)two.switch_count[prev][k]++;
                prev=k;
            }
            if(two.states[1].n>1 && two.states[0].n>1 && two.code(x,n)+2.*log(n)<one.code(x,n))return two;
            return one;
        }
    };
    HMM library[M]{};
    int used=0,state=0,steps=0;
    double links[M][M]{},outgoing[M]{};
    int step(int id,const Window& w){
        const int n=w.size,stride=max(2,n/4);
        if(steps++%stride)return state;
        const double* x=w.scaled.data();
        const int from=state;
        double best=1.e90;
        const double price=log(n)+.5*log(1.+steps);
        int start=0;
        for(int i=0;i<used;++i){
            const double transition=i==from?0.:log((used+outgoing[from])/(1.+links[from][i]));
            const double cost=library[i].code(x,n)+transition;
            if(cost<best){best=cost;state=i;}
        }
        if(id==77 && used){
            for(int h=n/4;h<=n*3/4;h+=stride){
                const double left=library[from].code(x,h)+log(n);
                for(int j=0;j<used;++j)if(j!=from){
                    const double cost=left+library[j].code(x+h,n-h);
                    if(cost<best){best=cost;state=j;start=h;}
                }
            }
        }
        HMM proposal;
        const int cut=id==71?0:n/2;
        for(int h=0;h<=cut && used<M;h+=stride){
            HMM candidate=HMM::estimate(x+h,n-h);
            const double model=(candidate.use_two?4:2)*price;
            const double extension=id==71?.5*log(2.+used*2.):log(2.+used);
            const double prior=h>0&&used?library[from].code(x,h)+log(n):0.;
            const double cost=prior+candidate.code(x+h,n-h)+model+extension;
            if(cost<best){best=cost;state=used;proposal=candidate;start=h;}
            if(!used)break;
        }
        if(state==used)library[used++]=proposal;
        else{
            const int pos=max(n-stride,start);
            library[state].fit(x+pos,n-pos);
        }
        links[from][state]++;outgoing[from]++;
        return state;
    }
};

struct Orbits {
    struct Dynamics {
        Vec coeff{};
        double mse=.2;
        double residual(const Vec& basis,double dx)const{
            return dx-std::inner_product(basis.begin(),basis.end(),coeff.begin(),0.);
        }
        void update(const Vec& basis,double error,double eta){
            const double w=eta*error/(.3+std::inner_product(basis.begin(),basis.end(),basis.begin(),0.));
            for(int j=0;j<D;++j){
                coeff[j]+=w*basis[j];
                if(j>=2)coeff[j]=std::copysign(max(0.,std::abs(coeff[j])-eta*.0008),coeff[j]);
            }
        }
    };
    Dynamics models[M]{};
    Vec starts[M][M]{},ends[M][M]{},last{};
    double transitions[M][M]{},weight[M]{};
    int n=0,state=0,steps=0;
    static Vec basis(double x,double y){return {1.,x,x*y,x*x};}
    int step(int id,const Window& window){
        if(steps++%3)return state;
        const auto& x=window.shape;
        int previous=state;
        const auto first=basis(x[1],x[0]);
        Dynamics fresh;
        double losses[M]{},lowest=1.e90;
        for(int it=0;it<4;++it)for(int j=2;j<H;++j){
            Vec a=basis(x[j-1],x[j-2]);
            fresh.update(a,fresh.residual(a,x[j]-x[j-1]),.32);
        }
        for(int k=0;k<=n && k<M;++k){
            const bool novel=k==n;
            Dynamics& m=novel?fresh:models[k];
            double s=0.;
            for(int j=2;j<H;++j)s+=sq(m.residual(basis(x[j-1],x[j-2]),x[j]-x[j-1]));
            s/=(H-2);
            double v=novel?max(.025,s):m.mse;
            if(novel)fresh.mse=v;
            double score=(H-2)*.5*(s/v+log(v));
            if(novel)score+=5.;
            if(id==72 && !novel && k!=previous){
                const double frequency=transitions[previous][k];
                score+=frequency>0?.5*std::log1p(norm2(last,ends[previous][k])+norm2(first,starts[previous][k])):2.;
            }
            if(id==73 && !novel)score-=log(.04+weight[k]);
            losses[k]=score;
            if(score<lowest){lowest=score;state=k;}
        }
        if(state==n){
            models[n]=fresh;
            weight[n]=0.;++n;
        }
        if(id==72 && state!=previous){
            const double eta=1./++transitions[previous][state];
            move_to(ends[previous][state],last,eta);
            move_to(starts[previous][state],first,eta);
        }
        if(id==73){
            double z=0.;
            for(int k=0;k<n;++k)z+=exp(lowest-losses[k]);
            const double rate=steps==1?1.:.48;
            for(int k=0;k<n;++k)weight[k]+=rate*(exp(lowest-losses[k])/z-weight[k]);
            state=int(std::max_element(weight,weight+n)-weight);
        }
        last=basis(x[H-1],x[H-2]);
        double mse[M]{};
        for(int j=H-3;j<H;++j){
            const auto a=basis(x[j-1],x[j-2]);
            double aggregate=0.;
            if(id==73)for(int i=0;i<n;++i)aggregate+=weight[i]*models[i].residual(a,x[j]-x[j-1]);
            for(int k=0;k<n;++k){
                const double w=id==72?double(k==state):weight[k];
                if(w<.001)continue;
                double e=models[k].residual(a,x[j]-x[j-1]);
                mse[k]+=sq(e)/3.;
                if(id==73)e=.6*e+.4*aggregate;
                models[k].update(a,e,.08*w);
            }
        }
        for(int k=0;k<n;++k){
            const double w=id==72?double(k==state):weight[k];
            if(w>=.001)models[k].mse=max(.025,models[k].mse+.2*w*(mse[k]-models[k].mse));
        }
        return state;
    }
};

struct Recurrence {
    struct Concept {
        Curve histogram{};
        Centers clusters;
        double average=0.;
        int count=0;
    } stored[M];
    int n=0,current=0,steps=0;
    int step(const Window& w){
        if(!(steps++%4)){
            Curve h{};
            for(int i=0;i<w.size;++i)h[std::clamp(int(4+2*w.scaled[i]),0,H-1)]+=1./w.size;
            double best=1.e90;
            for(int k=0;k<n;++k){
                double score=0.;
                for(int j=0;j<H;++j)score+=sq(sqrt(h[j])-sqrt(stored[k].histogram[j]));
                double cost=0.;
                stored[k].clusters.closest(w.summary,cost);
                score+=.1*min(3.,cost/(.1+stored[k].average));
                if(score<best){best=score;current=k;}
            }
            if(best>.62 && n<M)current=n++;
            Concept& c=stored[current];
            move_to(c.histogram,h,1./min(30,++c.count));
        }
        Concept& model=stored[current];
        int k=model.clusters.update(w.summary);
        model.average+=.12*(norm2(w.summary,model.clusters.x[k])-model.average);
        return current;
    }
};

struct Precision {
    Vec mu{},diagonal{1.,0.,0.,0.};
    double cov[D]{},mass=0,ld=0;
    int seen=0;
    static bool inverse(const Vec& p,Vec& result,double& logdet){
        double a[D][2*D]{};
        for(int i=0;i<D;++i){
            for(int j=0;j<D;++j)a[i][j]=p[std::abs(i-j)];
            a[i][i+D]=1.;
        }
        logdet=0.;
        for(int i=0;i<D;++i){
            const double pivot=a[i][i];
            if(pivot<.001)return false;
            logdet+=log(pivot);
            for(int k=i;k<D*2;++k)a[i][k]/=pivot;
            for(int j=0;j<D;++j)if(i!=j){
                const double factor=a[j][i];
                for(int k=i;k<D*2;++k)a[j][k]-=factor*a[i][k];
            }
        }
        result.fill(0.);
        for(int lag=0;lag<D;++lag)for(int j=0;j<D-lag;++j)result[lag]+=a[j][D+j+lag]/(D-lag);
        return true;
    }
    void update(const Vec& y){
        const double eta=1./min(120.,++mass);
        Vec diff{};
        for(int j=0;j<D;++j)diff[j]=y[j]-mu[j];
        move_to(mu,y,eta);
        for(int l=0;l<D;++l){
            double s=0.;
            for(int i=l;i<D;++i)s+=diff[i]*diff[i-l];
            cov[l]+=eta*((1.-eta)*s/(D-l)-cov[l]);
        }
        if(++seen%8)return;
        Vec inv{};
        inverse(diagonal,inv,ld);
        for(int iter=0;iter<3;++iter){
            Vec trial=diagonal;
            const double rate=.18/max(1.,cov[0]);
            for(int l=0;l<D;++l){
                trial[l]+=rate*(inv[l]-cov[l]);
                if(l)trial[l]=std::copysign(max(0.,std::abs(trial[l])-.065*rate),trial[l]);
            }
            Vec candidate{};double z=0.;
            if(!inverse(trial,candidate,z))break;
            diagonal=trial;ld=z;inv=candidate;
        }
    }
    double energy(const Vec& v)const{
        double q=-ld;
        for(int i=0;i<D;++i){
            const double x=v[i]-mu[i];
            q+=x*x*diagonal[0];
            for(int j=0;j<i;++j)q+=2*x*(v[j]-mu[j])*diagonal[i-j];
        }
        return .5*q;
    }
};

struct Toeplitz {
    Precision modes[K];
    Vec cost{},weight{};
    double motifs[K][K][K]{},totals[K][K]{};
    int before=-1,state=-1,n=0;
    int step(int id,const Window& w){
        Vec y{};
        for(int j=0;j<D;++j)y[j]=w.scaled[w.size-D+j];
        double best=1.e90;
        for(int j=0;j<n;++j)best=min(best,norm2(y,modes[j].mu));
        if(n<K && best>5.){
            modes[n].mu=y;
            cost[n]=n?3.:0.;
            ++n;
        }
        Vec next{};
        const double jump=3.;
        for(int j=0;j<n;++j){
            next[j]=min(cost[j],jump)+modes[j].energy(y);
            if(id==76 && before>=0 && state>=0){
                const double f=motifs[before][state][j];
                const double count=totals[before][state];
                if(count>=4. && f>=3. && j!=state){
                    const double lift=(f+1.)/(count+K)*((std::accumulate(weight.begin(),weight.end(),0.)+K)/(1.+weight[j]));
                    next[j]-=min(jump,.8*log(max(1.,lift)));
                }
            }
        }
        int k=int(std::min_element(next.begin(),next.begin()+n)-next.begin());
        for(int i=0;i<n;++i)cost[i]=min(jump,next[i]-next[k]);
        modes[k].update(y);
        weight[k]++;
        if(before>=0 && state>=0){motifs[before][state][k]++;totals[before][state]++;}
        before=state;state=k;
        return k;
    }
};

struct Confusion {
    using Patch=array<double,3>;
    struct Segment{
        Patch examples[12]{};
        int used=0;
        void add(Patch p){examples[used++%12]=p;}
        double nearest(Patch p,int skip=-1)const{
            double d=1.e90;
            for(int j=0;j<min(used,12);++j)if(j!=skip)d=min(d,norm2(examples[j],p));
            return d;
        }
    } memory[M];
    int n=0,state=0,steps=0;
    int step(const Window& w){
        if(steps++%4)return state;
        Patch p[12];
        int z=min(12,w.size-2);
        for(int i=0;i<z;++i)std::copy_n(w.scaled.begin()+w.size-z-2+i,3,p[i].begin());
        const int separation=z<8?1:2;
        int cut=0;double best=.78;
        int neighbor[12]{};
        for(int i=0;i<z;++i){
            double near=1.e90;
            for(int k=0;k<z;++k)if(std::abs(k-i)>=separation){
                const double d=norm2(p[i],p[k]);
                if(d<near){near=d;neighbor[i]=k;}
            }
        }
        for(int j=3;j<=z-3;++j){
            double score=0.;
            for(int i=0;i<z;++i){
                if((neighbor[i]<j)==(i<j))score+=.5/(i<j?j:z-j);
            }
            if(score>best){best=score;cut=j;}
        }
        if(!n || cut){
            Segment proposal;
            for(int i=cut;i<z;++i)proposal.add(p[i]);
            double overlap=-1;
            for(int j=0;j<n;++j){
                const int ref=min(memory[j].used,12);
                int errors=0,reverse=0;
                for(int i=cut;i<z;++i)errors+=memory[j].nearest(p[i])<=proposal.nearest(p[i],i-cut);
                for(int i=0;i<ref;++i){
                    const Patch& v=memory[j].examples[i];
                    reverse+=proposal.nearest(v)<=memory[j].nearest(v,i);
                }
                double rate=.5*(double(errors)/(z-cut)+double(reverse)/max(1,ref));
                if(rate>overlap){overlap=rate;state=j;}
            }
            if(overlap<.22 && n<M)state=n++;
        }
        for(int i=max(z-4,cut);i<z;++i)memory[state].add(p[i]);
        return state;
    }
};

struct Dimension {
    Vec points[48]{};
    int label[48]{},steps=0;
    Vec shape{1.,3.,5.,8.},rate{1.,1.,1.,1.};
    int step(const Vec& x){
        const int n=min(48,steps);
        int k=0;
        if(n>4){
            double nearest[3]{1.e90,1.e90,1.e90};int idx[3]{};
            for(int j=0;j<n;++j){
                double d=norm2(x,points[j])+1.e-9;
                int p=j;
                for(int i=0;i<3 && d<nearest[2];++i)if(d<nearest[i]){
                    std::swap(d,nearest[i]);std::swap(p,idx[i]);
                }
            }
            const double z=.5*log(nearest[1]/nearest[0]);
            Vec post{};
            for(int j=0;j<K;++j){
                const double dimension=std::clamp(shape[j]/rate[j],.1,16.);
                post[j]=log(dimension)-dimension*z;
                for(int i=0;i<3;++i)post[j]+=.24*(label[idx[i]]==j);
            }
            softmax(post);k=argmax(post);
            for(int j=0;j<K;++j){
                shape[j]=.985*shape[j]+post[j];
                rate[j]=.985*rate[j]+post[j]*z+.0001;
            }
        }
        points[steps%48]=x;label[steps++%48]=k;
        return k;
    }
};

struct Story : Pool {
    double transition[M][M]{},duration[M]{},coarse[M][M]{};
    int prev=-1;
    int step(const Input& a,const Window& w,int t){
        Vec z=w.summary;
        for(int j=1;j<min(3,a.d);++j){
            double s=0.,ss=0.;
            for(int i=t+1-w.size;i<=t;++i){s+=a(i,j);ss+=sq(a(i,j));}
            z[1+j]=s/sqrt(w.size*ss+1.e-12);
        }
        double d;
        int k=nearest(z,d);
        if(k<0 || (d>.19 && !b[weakest()].n)){
            k=weakest();fresh(k,z,t);
        }else b[k].add(z,t);
        if(prev>=0){
            ++duration[prev];
            if(prev!=k)transition[prev][k]++;
        }
        prev=k;
        if(t%32)return label[k];
        int n=0;
        for(auto& u:b)n+=u.n>0;
        Groups tree;
        while(n>K){
            int left=-1,right=-1;
            double sum[M][M]{};int pairs[M][M]{};
            for(int i=0;i<M;++i)if(b[i].n)for(int j=0;j<i;++j)if(b[j].n){
                int first=tree.find(i),second=tree.find(j);
                if(first==second)continue;
                if(first<second)std::swap(first,second);
                sum[first][second]+=sqrt(norm2(b[i].x,b[j].x));pairs[first][second]++;
            }
            double smallest=1.e90;
            for(int i=0;i<M;++i)for(int j=0;j<i;++j)if(pairs[i][j]){
                const double dist=sum[i][j]/pairs[i][j];
                if(dist<smallest){smallest=dist;left=i;right=j;}
            }
            if(left<0)break;
            tree.link(left,right);--n;
        }
        double total[M]{};
        for(auto& row:coarse)std::fill_n(row,M,0.);
        for(int i=0;i<M;++i){
            const int ii=tree.find(i);
            total[ii]+=duration[i];
            for(int j=0;j<M;++j)if(tree.find(j)!=ii)coarse[ii][tree.find(j)]+=transition[i][j];
        }
        int node=tree.find(k);
        const double exits=std::accumulate(coarse[node],coarse[node]+M,0.);
        if(exits>0 && total[node]/exits<1.6){
            const int target=int(std::max_element(coarse[node],coarse[node]+M)-coarse[node]);
            tree.link(node,target);
        }
        remap(tree);
        return label[k];
    }
};

struct Dictionary {
    Curve atoms[D]{};
    Vec last{},mean{};
    Centers c;
    int n=0;
    int step(const Curve& v){
        if(!n)for(int j=0;j<D;++j)for(int h=0;h<H;++h)
            atoms[j][h]=std::cos((h+.5)*std::numbers::pi*j/H)*.45;
        Vec code=last;
        Curve residual{};
        for(int pass=0;pass<=4;++pass){
            residual=v;
            for(int j=0;j<D;++j)for(int h=0;h<H;++h)residual[h]-=code[j]*atoms[j][h];
            if(pass==4)break;
            for(int j=0;j<D;++j){
                const double update=std::inner_product(residual.begin(),residual.end(),atoms[j].begin(),0.)-
                                     .65*(code[j]-mean[j]);
                const double trial=code[j]+.18*update;
                code[j]=std::copysign(max(0.,std::abs(trial)-.01),trial);
            }
        }
        for(int j=0;j<D;++j){
            for(int h=0;h<H;++h)atoms[j][h]+=.006*code[j]*residual[h];
            double norm=sqrt(std::inner_product(atoms[j].begin(),atoms[j].end(),atoms[j].begin(),0.));
            if(norm>1.)for(double& y:atoms[j])y/=norm;
        }
        last=code;
        move_to(mean,code,1./min(4,++n));
        return c.update(code,1.);
    }
};

struct TemporalNeural : Encoder {
    Vec previous{},prob_freq{},cell{},hidden{},predictor{.5,.5,.5,.5};
    double markov[K][K]{};
    Vec latent_scale{-2.,-2.,-2.,-2.};
    int state=0,history[8]{};
    Curve spectrum(const Curve& x)const{
        Curve y{};
        for(int k=0;k<=H/2;++k){
            double co=0.,si=0.;
            for(int j=0;j<H;++j){
                const double theta=2.*std::numbers::pi*k*j/H;
                co+=x[j]*std::cos(theta);si+=x[j]*std::sin(theta);
            }
            y[k]=co/H;
            if(k>0 && k<H/2)y[k+H/2]=si/H;
        }
        return y;
    }
    int contrast(int id,const Curve& x,Rng& r){
        Curve input=x;
        if(id==81){
            const Curve freq=spectrum(x);
            for(int j=0;j<H;++j){
                const double trend=(x[max(0,j-1)]+x[j]+x[min(H-1,j+1)])/3.;
                input[j]=.5*(j<H/2?trend:x[j]-trend)+freq[j];
            }
        }
        const Vec z=encode(input);
        Vec g{},local=z;
        Vec remote{};
        if(steps>0){
            for(int j=0;j<D;++j)g[j]=previous[j]-z[j];
            for(int j=0;j<min(3,steps);++j)move_to(local,bank[(steps+7-j)%8],1./(j+2));
        }
        if(steps>=8){
            remote=bank[steps%8];
            for(int j=1;j<4;++j)move_to(remote,bank[(steps+j)%8],1./(j+1));
            const double d=norm2(remote,local);
            if(id==80){
                for(int j=0;j<D;++j)g[j]+=(local[j]-remote[j])/(.2+d);
            }else{
                const int index=int(r()%8);
                const double near=norm2(local,bank[index]);
                if(near>.12)for(int j=0;j<D;++j)g[j]+=(local[j]-bank[index][j])/(.2+near);
                for(int p=0;p<D;++p)g[p]+=.3*(local[p]-z[p]);
            }
        }
        back(input,g);
        previous=z;
        bank[steps%8]=z;
        const int chosen=centers.update(z,.5);
        history[steps%8]=chosen;
        int votes[K]{};
        for(int h=0;h<min(4,steps+1);++h)++votes[history[(steps+8-h)%8]];
        state=votes[chosen]==*std::max_element(votes,votes+K)?chosen:int(std::max_element(votes,votes+K)-votes);
        return state;
    }
    int step(int id,const Curve& x,Rng& r){
        if(!steps)init(r);
        if(id==80 || id==81){
            int k=contrast(id,x,r);++steps;
            return k;
        }
        const Vec z=encode(x);
        Vec zsample=z;
        if(!steps){
            for(int k=0;k<K;++k)for(int i=0;i<D;++i)centers.x[k][i]=random01(r)-.5;
            prob_freq.fill(.25);
        }
        Vec p{},target{},grad{};
        double total=0.;
        for(int k=0;k<K;++k){
            const double d=norm2(z,centers.x[k]);
            p[k]=1./(1.+d);
            if(id==85)p[k]=exp(-3.*d)*(1.+markov[state][k]);
            total+=p[k];
        }
        double target_sum=0.;
        for(int k=0;k<K;++k){
            p[k]/=total;
            target[k]=sq(p[k])/max(.001,prob_freq[k]);
            prob_freq[k]+=.03*(p[k]-prob_freq[k]);
            target_sum+=target[k];
        }
        const int chosen=argmax(p);
        if(id==85 && steps){
            for(auto& row:markov)for(double& d:row)d*=.97;
            markov[state][chosen]+=1.;
        }
        if(id==86){
            std::normal_distribution<double> gaussian;
            for(int j=0;j<D;++j){
                const double delta=z[j]-predictor[j]*hidden[j];
                grad[j]-=.15*delta+.01*z[j];
                predictor[j]=std::clamp(predictor[j]+.02*hidden[j]*delta,-1.5,1.5);
                const double gate=sigmoid(z[j]+hidden[j]);
                cell[j]=(.85-.3*gate)*cell[j]+gate*std::tanh(z[j]+.2*hidden[j]);
                hidden[j]=sigmoid(z[j])*std::tanh(cell[j]);
                zsample[j]+=gaussian(r)*exp(.5*latent_scale[j]);
            }
        }
        if(id==85)zsample=centers.x[chosen];
        Vec reconstruction{};
        for(int i=0;i<H;++i){
            double decoded=0.,continuous=0.;
            for(int j=0;j<D;++j){decoded+=decode[j][i]*zsample[j];continuous+=decode[j][i]*z[j];}
            double error=std::clamp(x[i]-decoded,-2.,2.);
            const double aux=id==85?.5*std::clamp(x[i]-continuous,-2.,2.):0.;
            for(int j=0;j<D;++j){
                reconstruction[j]+=(error+aux)*decode[j][i]/H;
                decode[j][i]+=.008*(error*zsample[j]+aux*z[j]);
            }
        }
        for(int j=0;j<D;++j){
            grad[j]+=reconstruction[j];
            if(id==86)latent_scale[j]=std::clamp(latent_scale[j]+.0005*(reconstruction[j]*(zsample[j]-z[j])+
                .01*(1.-exp(latent_scale[j]))),-5.,0.);
        }
        for(int k=0;k<K;++k){
            const double alpha=(target[k]/target_sum-p[k])/(1.+norm2(z,centers.x[k]));
            const bool adjacent=std::popcount(unsigned(chosen^k))==1;
            for(int j=0;j<D;++j){
                double diff=z[j]-centers.x[k][j];
                if(id==85){
                    if(chosen==k)grad[j]-=.35*diff;
                    centers.x[k][j]+=(chosen==k?.06:(adjacent?.008:0.))*diff;
                }else{
                    grad[j]-=2.*alpha*diff;
                    centers.x[k][j]=std::clamp(centers.x[k][j]+(.07*alpha+.007*p[k]+
                        (id==86&&adjacent?.002:0.))*diff,-2.,2.);
                }
            }
        }
        back(x,grad);
        ++steps;
        return state=chosen;
    }
};

struct Interval {
    struct Band{
        Curve mean{},scatter{},mass{};
        int label=-1,last=-1;
        double residual(const Curve& x,int shift)const{
            double score=0.;
            for(int j=0;j<H;++j){
                const int i=j+shift;
                if(i<0 || i>=H || mass[i]==0){score+=.5;continue;}
                const double margin=.09+sqrt(scatter[i]/mass[i]);
                score+=sq(max(0.,std::abs(x[j]-mean[i])-margin));
            }
            return score/H;
        }
        void add(const Curve& x,int shift,int t){
            for(int j=0;j<H;++j){
                const int i=j+shift;
                if(i<0 || i>=H)continue;
                double u=x[j]-mean[i];
                mean[i]+=u/++mass[i];scatter[i]+=u*(x[j]-mean[i]);
            }
            last=t;
        }
        void combine(const Band& b){
            for(int i=0;i<H;++i)if(b.mass[i]){
                const double f=b.mass[i]/(mass[i]+b.mass[i]);
                scatter[i]+=b.scatter[i]+f*mass[i]*sq(mean[i]-b.mean[i]);
                mean[i]+=f*(b.mean[i]-mean[i]);mass[i]+=b.mass[i];
            }
        }
    };
    Band p[M]{};
    int next=0;
    int step(const Curve& x,int t){
        int winner=-1,shift=0,old=0;
        double best=.4;
        for(int k=0;k<M;++k){
            if(p[k].last<p[old].last)old=k;
            if(p[k].label<0)continue;
            for(int off=-2;off<=2;++off){
                const double d=p[k].residual(x,off);
                if(d<best){best=d;winner=k;shift=off;}
            }
        }
        if(winner<0){
            winner=old;p[old]=Band{};p[old].label=next++;
        }
        p[winner].add(x,shift,t);
        if(t%16==0)for(int j=0;j<M;++j)if(j!=winner && p[j].label>=0 &&
            p[winner].residual(p[j].mean,0)<.025 && p[j].residual(p[winner].mean,0)<.025){
            p[winner].combine(p[j]);
            p[j]=Band{};
        }
        return p[winner].label;
    }
};

inline void normalize(Curve& a,bool center){
    if(center){
        double avg=std::accumulate(a.begin(),a.end(),0.)/H;
        for(double& x:a)x-=avg;
    }
    const double mag=sqrt(std::inner_product(a.begin(),a.end(),a.begin(),0.)+1.e-12);
    for(double& x:a)x/=mag;
}
struct Spectral {
    Curve p[K]{},matrix[K][H]{};
    int n=0;
    int step(int id,Curve x){
        const bool center=id==88;
        normalize(x,center);
        if(std::inner_product(x.begin(),x.end(),x.begin(),0.)<1.e-9){
            for(int k=0;k<n;++k)
                if(std::inner_product(p[k].begin(),p[k].end(),p[k].begin(),0.)<1.e-9)return k;
            x.fill(0.);
        }
        Curve aligned{};
        double best=-1.e80;int winner=0;
        for(int k=0;k<n;++k)for(int shift=1-H;shift<H;++shift){
            double cc=0,energy=0;
            for(int j=max(0,-shift);j<min(H,H-shift);++j){
                cc+=p[k][j]*x[j+shift];energy+=sq(x[j+shift]);
            }
            if(energy<1.e-9)continue;
            const double score=center?cc:sq(cc)/energy;
            if(score>best){
                best=score;winner=k;
                for(int j=0;j<H;++j)aligned[j]=(j+shift<0||j+shift>=H)?0.:x[j+shift];
            }
        }
        if(n<K && best<.68){
            winner=n++;p[winner]=aligned=x;
        }
        normalize(aligned,center);
        auto& m=matrix[winner];
        int pivot=0;
        for(int i=0;i<H;++i){
            for(int j=0;j<H;++j)m[i][j]=.985*m[i][j]+aligned[i]*aligned[j];
            if(m[i][i]>m[pivot][pivot])pivot=i;
        }
        Curve eigen=p[winner];
        if(std::inner_product(eigen.begin(),eigen.end(),eigen.begin(),0.)<.01)eigen=m[pivot];
        for(int iter=0;iter<3;++iter){
            Curve y{};
            for(int j=0;j<H;++j)y[j]=std::inner_product(m[j].begin(),m[j].end(),eigen.begin(),0.);
            if(std::inner_product(y.begin(),y.end(),y.begin(),0.)<1.e-20)y=m[pivot];
            normalize(y,center);eigen=y;
        }
        if(center && std::inner_product(eigen.begin(),eigen.end(),p[winner].begin(),0.)<0.)
            for(double& v:eigen)v=-v;
        p[winner]=eigen;
        return winner;
    }
};

struct Shapelets {
    Curve archive[M]{},templates[D]{};
    int n=0,used=0;
    Centers c;
    static Curve snippet(const Curve& x,int offset){
        Curve z{};
        if(x[offset]==x[offset+1] && x[offset]==x[offset+2])return z;
        const double mean=(x[offset]+x[offset+1]+x[offset+2])/3.;
        for(int j=0;j<3;++j)z[j]=x[offset+j]-mean;
        normalize(z,false);
        return z;
    }
    static double distance(const Curve& pattern,const Curve& x){
        double d=1.e90;
        for(int j=0;j<H-2;++j)d=min(d,norm2(pattern,snippet(x,j)));
        return sqrt(d);
    }
    void discover(){
        bool remaining[M];
        std::fill_n(remaining,M,true);
        Curve cache[M][H-2]{};
        for(int i=0;i<M;++i)for(int j=0;j<H-2;++j)cache[i][j]=snippet(archive[i],j);
        for(int f=0;f<D;++f){
            if(std::count(remaining,remaining+M,true)<4)std::fill_n(remaining,M,true);
            double best=-1.e90,threshold=0.;
            for(int i=0;i<M;++i)if(remaining[i])for(int j=0;j<H-2;++j){
                const auto& candidate=cache[i][j];
                if(std::find(templates,templates+used,candidate)!=templates+used)continue;
                double values[M];int len=0;
                for(int h=0;h<M;++h)if(remaining[h]){
                    double nearest=1.e90;
                    for(const auto& sub:cache[h])nearest=min(nearest,norm2(candidate,sub));
                    values[len++]=sqrt(nearest);
                }
                std::sort(values,values+len);
                double l1=0,l2=0,r1=std::accumulate(values,values+len,0.);
                double r2=std::inner_product(values,values+len,values,0.);
                for(int split=1;split<len-1;++split){
                    double x=values[split-1];
                    l1+=x;l2+=x*x;r1-=x;r2-=x*x;
                    if(split<2 || values[split-1]==values[split])continue;
                    const double a=l1/split,b=r1/(len-split);
                    const double gap=b-a-sqrt(max(0.,l2/split-a*a))-sqrt(max(0.,r2/(len-split)-b*b));
                    if(gap>best){
                        best=gap;templates[f]=candidate;
                        threshold=.5*(values[split-1]+values[split]);
                    }
                }
            }
            if(best==-1.e90)break;
            ++used;
            for(int i=0;i<M;++i)if(distance(templates[f],archive[i])<=threshold)remaining[i]=false;
        }
    }
    int step(const Curve& x){
        if(!used){
            archive[n++%M]=x;
            if(n<M)return -1;
            discover();
            if(!used)return -1;
        }
        Vec y{};
        for(int i=0;i<used;++i)y[i]=distance(templates[i],x);
        return c.update(y,.68);
    }
};

struct Dba {
    Curve center[K]{},counts[K]{};
    int n=0;
    int step(const Curve& x){
        int winner=0;double best=1.e90;
        for(int k=0;k<n;++k){
            const double d=elastic(center[k],x,false);
            if(d<best){winner=k;best=d;}
        }
        if(n<K && best>1.45){
            center[n]=x;
            counts[n].fill(1.);
            return n++;
        }
        Curve aligned{};
        Curve mass{};
        elastic(center[winner],x,false,&aligned,&mass);
        for(int j=0;j<H;++j){
            counts[winner][j]=min(120.,counts[winner][j]+mass[j]);
            center[winner][j]+=mass[j]*(aligned[j]-center[winner][j])/counts[winner][j];
        }
        return winner;
    }
};

struct Alignment {
    Curve samples[K][3]{};
    double norms[K][3]{},sum[K]{};
    int size[K]{},insert[K]{},n=0;
    array<double,1025> affinity{};
    Alignment(){
        for(int i=0;i<=1024;++i){
            const double z=exp(-.5*sq(i/64.));
            affinity[i]=z/(2.-z);
        }
    }
    double kernel(const Curve& x,const Curve& y)const{
        double buf[H+1]{1.};
        for(int i=0;i<H;++i){
            double old=buf[0];buf[0]=0.;
            for(int j=1;j<=H;++j){
                const double v=affinity[min(1024,int(std::abs(x[i]-y[j-1])*64.+.5))];
                const double h=buf[j];
                buf[j]=v*(old+h+buf[j-1]);old=h;
            }
        }
        return buf[H];
    }
    int step(const Curve& x){
        const double norm=sqrt(max(1.e-50,kernel(x,x)));
        double best=1.e90,cross[K][3]{};int winner=0;
        for(int k=0;k<n;++k){
            double q=0.;
            for(int j=0;j<size[k];++j){
                cross[k][j]=kernel(x,samples[k][j])/(norm*norms[k][j]);
                q+=cross[k][j];
            }
            const double cost=1.-2.*q/size[k]+sum[k]/sq(size[k]);
            if(cost<best){best=cost;winner=k;}
        }
        if(n<K && best>.96)winner=n++;
        int idx=insert[winner]++%3;
        if(size[winner]==3){
            for(int j=0;j<3;++j)if(j!=idx)sum[winner]-=2.*kernel(samples[winner][j],samples[winner][idx])/
                (norms[winner][j]*norms[winner][idx]);
        }else{
            sum[winner]++;++size[winner];
        }
        for(int j=0;j<size[winner];++j)if(j!=idx)sum[winner]+=2.*cross[winner][j];
        samples[winner][idx]=x;norms[winner][idx]=norm;
        return winner;
    }
};

}

inline bool temporal(int id,const Input& a,Output& out){
    using namespace regime_temporal;
    if(id<71 || id>92)return false;
    Rng rng(a.seed);
    if(id==71 || id==77)replay<Scope>(a,out,[id](auto& m,const Window& w,int){return m.step(id,w);});
    else if(id==72 || id==73)replay<Orbits>(a,out,[id](auto& m,const Window& w,int){return m.step(id,w);});
    else if(id==74)replay<Recurrence>(a,out,[](auto& m,const Window& w,int){return m.step(w);});
    else if(id==75 || id==76)replay<Toeplitz>(a,out,[id](auto& m,const Window& w,int){return m.step(id,w);});
    else if(id==78)replay<Confusion>(a,out,[](auto& m,const Window& w,int){return m.step(w);});
    else if(id==79)replay<Dimension>(a,out,[](auto& m,const Window& w,int){return m.step(w.summary);});
    else if(id==82)replay<Story>(a,out,[&](auto& m,const Window& w,int t){return m.step(a,w,t);});
    else if(id==83)replay<Dictionary>(a,out,[](auto& m,const Window& w,int){return m.step(w.shape);});
    else if(id<=86)replay<TemporalNeural>(a,out,[&](auto& m,const Window& w,int t){
        return m.step(id,a.d>1?panel(a,w,t):w.shape,rng);
    });
    else if(id==87)replay<Interval>(a,out,[](auto& m,const Window& w,int t){return m.step(w.shape,t);});
    else if(id==88 || id==89)replay<Spectral>(a,out,[id](auto& m,const Window& w,int){return m.step(id,w.shape);});
    else if(id==90)replay<Shapelets>(a,out,[](auto& m,const Window& w,int){return m.step(w.shape);});
    else if(id==91)replay<Dba>(a,out,[](auto& m,const Window& w,int){return m.step(w.shape);});
    else replay<Alignment>(a,out,[](auto& m,const Window& w,int){return m.step(w.shape);});
    return true;
}

inline std::map<int,std::string> temporal_methods(){
    return {
        {71,"This version compares Gaussian hidden Markov models with one or two states using an approximate minimum description length (MDL) score."},
        {72,"The implementation fits quadratic equations to changes in returns and stores pairs of lagged observations at transitions."},
        {73,"A single layer of quadratic models uses prediction errors to update the switching weights."},
        {74,"The adaptation combines Hellinger distances between stored histograms with incrementally updated cluster centers."},
        {75,"An online update fits a Toeplitz precision matrix across four observations using proximal steps and reports the final state of the Viterbi path."},
        {76,"This adaptation adjusts TICC transition costs using the frequency of recurring three-state patterns."},
        {77,"This version applies minimum description length segmentation to a bounded window of past observations."},
        {78,"This adaptation tests local splits and merges segments using one-nearest-neighbor classification errors, leaving prior labels unchanged."},
        {79,"The online estimator uses a Pareto mixture for the ratio of the first two neighbor distances and incorporates local label agreement."},
        {80,"The compact recurrent encoder learns local stability through contrastive updates and assigns states by a vote using only current and past windows."},
        {81,"The implementation combines time and frequency views through an eight-point discrete Fourier transform and excludes similar windows from the negative examples."},
        {82,"The implementation builds an average-linkage hierarchy (UPGMA) over microstates and aggregates their transition rates."},
        {83,"An online dictionary encodes successive windows with a penalty for departing from the recent average of the codes."},
        {84,"The compact DTC model combines a recurrent autoencoder, Student’s t membership weights and an increasingly focused target for the KL divergence objective."},
        {85,"This implementation uses two reconstruction paths, a self-organizing map and adaptive Markov transition weights."},
        {86,"The compact version combines a probabilistic two-by-two map, a variational encoder and a gated recurrent predictor."},
        {87,"The implementation shifts each curve as a whole, estimates a dispersion band for each segment and periodically merges similar profiles."},
        {88,"Online k-Shape uses normalized cross-correlation and power iteration to update the leading eigenvector of each cluster."},
        {89,"The online estimator aligns eight segments, optimizes the scale factor and updates the dominant spectral direction."},
        {90,"This U-Shapelets adaptation clusters windows by their minimum distance to each selected fragment."},
        {91,"Online DTW barycenter averaging (DBA) updates the selected center after each window using the alignment path."},
        {92,"Kernel k-means uses a normalized global alignment kernel with a lookup table for local similarities."}
    };
}
