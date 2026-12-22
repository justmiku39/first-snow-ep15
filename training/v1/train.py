"""Train two small networks from referee-generated sparring replays. No other entries used."""
import torch as t,torch.nn as nn, numpy as np,time
import torch.nn.functional as F
from pathlib import Path
t.manual_seed(13373)
t.set_float32_matmul_precision('high')
print(t.__version__,t.cuda.get_device_name(),flush=True)
def load(k):
    d=np.memmap(k+'.bin',dtype=np.float32,mode='c').reshape(-1,156)
    g=t.empty(d.shape,device='cuda')
    for i in range(0,len(d),65536):g[i:i+65536].copy_(t.from_numpy(d[i:i+65536]))
    print(k,g.shape,flush=True)
    return g
data=load('train')
test=load('test')
def train(name,h1,h2,out,epoch):
    val=name=='value'
    def keep(a):
        return t.where((a[:,147]==2) if val else (a[:,146]>0))[0]
    ii=keep(data)
    vv=keep(test)
    print(name,len(ii),len(vv),flush=True)
    net=nn.Sequential(nn.Linear(144,h1),nn.ReLU(),nn.Linear(h1,h2),nn.ReLU(),nn.Linear(h2,out)).cuda()
    opt=t.optim.AdamW(net.parameters(),lr=.003,weight_decay=.012,fused=True)
    sched=t.optim.lr_scheduler.OneCycleLR(opt,.004,epochs=epoch,steps_per_epoch=(len(ii)+4095)//4096,pct_start=.1,div_factor=5,final_div_factor=8)
    def loss(b,check=False):
        y=net(b[:,:144]);z=b[:,144:]
        if val:
            u=z[:,4:10]
            l=((y[:,:6]-u)**2).mean()+.055*F.binary_cross_entropy_with_logits(y[:,6:12],(u>0).float())
            if check:return t.stack([l,((y[:,2:4]-u[:,2:4])**2).mean().sqrt()*150,(y[:,2:4]-u[:,2:4]).abs().mean()*150])
        else:
            a=z[:,0].long()
            l=F.cross_entropy(y[:,:16],a)+.28*F.cross_entropy(y[:,16:23],z[:,1].long())+.09*((y[:,23:25]-z[:,10:12])**2).mean()
            if check:return t.stack([l,(y[:,:16].argmax(1)==a).float().mean(),(y[:,23:25]-z[:,10:12]).abs().mean()])
        return l
    start=time.time();best=1e6
    for e in range(epoch):
        net.train()
        for ids in ii[t.randperm(len(ii),device='cuda')].split(4096):
            opt.zero_grad(set_to_none=True)
            l=loss(data.index_select(0,ids))
            l.backward();opt.step();sched.step()
        net.eval()
        with t.no_grad():
            v=t.stack([loss(test.index_select(0,ids),True)*len(ids) for ids in vv.split(16384)]).sum(0)/len(vv)
            sc=v.cpu().tolist()
        if sc[0]<best:
            best=sc[0];t.save(net.state_dict(),name+'.pt')
        if e%3==0 or e+1==epoch:print(name,e+1,*[round(a,5) for a in sc],round(time.time()-start,1),flush=True)
    print('best',name,best,flush=True)
train('policy',96,64,32,27)
train('value',96,64,16,35)
print('peak GPU allocated MiB',t.cuda.max_memory_allocated()/2**20)
