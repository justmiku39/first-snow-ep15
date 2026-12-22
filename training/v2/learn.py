"""Train the short horizon opponent prior and state value on local referee logs."""
import torch as t,torch.nn as nn,numpy as np,time,sys
import torch.nn.functional as F
from pathlib import Path
seed=351267
t.manual_seed(seed)
t.set_float32_matmul_precision('high')
print(t.__version__,t.cuda.get_device_name(),flush=True)
tag=sys.argv[1] if len(sys.argv)>1 else 'r3'
outdir=Path(tag);outdir.mkdir(exist_ok=True)
def load(k):
    d=np.memmap('data/'+tag+'_'+k+'.bin',dtype=np.int8,mode='c').reshape(-1,304)
    g=t.empty((len(d),240),dtype=t.int8,device='cuda')
    z=t.empty((len(d),16),device='cuda')
    for i in range(0,len(d),32768):
        b=d[i:i+32768]
        g[i:i+32768].copy_(t.from_numpy(b[:,:240].copy()))
        z[i:i+32768].copy_(t.from_numpy(b[:,240:].copy().view(np.float32)))
    print(k,g.shape,flush=True)
    return g,z
data,labels=load('train')
test,targets=load('test')
def train(name,h1,h2,out,epoch):
    val=name=='value'
    def keep(z):
        return t.where(((z[:,12]>0)&(z[:,3]==2)) if val else ((z[:,2]>0)&(z[:,12]==0)&(z[:,13]>0)))[0]
    ii=keep(labels);vv=keep(targets)
    n=144 if val else 240
    print(name,len(ii),len(vv),flush=True)
    net=nn.Sequential(nn.Linear(n,h1),nn.ReLU(),nn.Linear(h1,h2),nn.ReLU(),nn.Linear(h2,out)).cuda()
    opt=t.optim.AdamW(net.parameters(),lr=.003,weight_decay=.015,fused=True)
    sched=t.optim.lr_scheduler.OneCycleLR(opt,.003,epochs=epoch,steps_per_epoch=(len(ii)+4095)//4096,pct_start=.1,div_factor=5,final_div_factor=10)
    def loss(x,z,ids,check=False):
        u=x.index_select(0,ids)[:,:n].float()*(1/127.)
        y=net(u);z=z.index_select(0,ids)
        if val:
            target=z[:,4:10]
            l=((y[:,:6]-target)**2).mean()+.042*F.binary_cross_entropy_with_logits(y[:,6:12],(target>0).float())
            if check:return t.stack([l,((y[:,2:4]-target[:,2:4])**2).mean().sqrt()*150,(y[:,2:4]-target[:,2:4]).abs().mean()*150])
        else:
            a=z[:,0].long()
            l=F.cross_entropy(y[:,:16],a)+.34*F.cross_entropy(y[:,16:23],z[:,1].long())+.12*((y[:,23:25]-z[:,10:12])**2).mean()+.36*F.cross_entropy(y[:,25:54],z[:,14].long())
            if check:return t.stack([l,(y[:,:16].argmax(1)==a).float().mean(),(y[:,23:25]-z[:,10:12]).abs().mean(),(y[:,25:54].argmax(1)==z[:,14]).float().mean()])
        return l
    start=time.time();best=1e6
    for e in range(epoch):
        net.train()
        for ids in ii[t.randperm(len(ii),device='cuda')].split(4096):
            opt.zero_grad(set_to_none=True)
            l=loss(data,labels,ids)
            l.backward();opt.step();sched.step()
        net.eval()
        with t.no_grad():
            v=t.stack([loss(test,targets,ids,True)*len(ids) for ids in vv.split(16384)]).sum(0)/len(vv)
            sc=v.cpu().tolist()
        if sc[0]<best:
            best=sc[0];t.save(net.state_dict(),outdir/(name+'.pt'))
        if e%3==0 or e+1==epoch:print(name,e+1,*[round(a,6) for a in sc],round(time.time()-start,1),flush=True)
    print('best',name,best,flush=True)
train('policy',160,112,56,44)
train('value',96,64,16,34)
print('peak GPU allocated MiB',t.cuda.max_memory_allocated()/2**20)
