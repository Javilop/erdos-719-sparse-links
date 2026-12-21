// If a seven x has a low neighbor y of degree five with three tips,
// the 18 cases from low_seven.py suffice. Test another neighboring seven z.
#include "pairs.hpp"

int main(int argc,char** argv){
    require(argc==4,"usage: with_five stars.txt low.txt joined.txt");
    Graphs g(argv[1]);
    std::ifstream input(argv[2]);
    std::ofstream out(argv[3]);
    Mask A,B; int t;
    int cases=0, checks=0, systems=0;
    while(input>>B>>t>>A) {
        ++cases;
        // x=7, y=6. If t=6 the extra neighbor at y is outside N[x].
        require(t>=3&&t<=6&&B<=all6&&A<=all7,"bad five input");
        int z=t==3?4:3;
        Mask R=0;
        for(int j=0;j<6;j++) if(j!=z&&(B&edge(z,j))) R|=bit(j);
        int c=sizeOf(R);
        Mask optional=63^(R|bit(z));
        // S consists of R plus any subset of the other x-neighbors except y.
        for(Mask more=optional;;more=(more-1)&optional) {
            int s=c+sizeOf(more);
            Order order{},p{};
            int a=0;
            for(Mask part:{R,more,optional^more,bit(6),bit(z)}) {
                for(Mask h=part;h;h&=h-1) {
                    p[low(h)]=a;
                    order[a++]=low(h);
                }
            }
            Mask left=g.permute(B|(7u<<15),p);
            require((left>>15)==bit(c)-1,"common tips");
            for(Mask right:g.links[c]){
                ++checks;
                if(g.reduce(left&all6,right,c,s)) continue;
                // Fresh positions at z can include y's external neighbor once.
                for(int same=s;same<=(t==6?6:s);same++){
                    out<<B<<" "<<t<<" "<<A<<" "<<z<<" ";
                    for(int i=0;i<s;i++)out<<order[i];
                    out<<" "<<right<<" "<<same<<"\n";
                    ++systems;
                }
            }
            if(!more)break;
        }
    }
    out.close();
    require(input.eof()&&out.good(),"input or output error");
    std::cout<<"five and two sevens: "<<cases<<" initial, "<<checks
             <<" pairs, "<<systems<<" terminal\n";
    require(cases==18&&checks==139196&&systems==116,"five and sevens count");
}
