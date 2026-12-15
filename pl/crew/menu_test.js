const vm=require('node:vm'),assert=require('node:assert'),fs=require('node:fs')
const elements={},localStorage=new Map()
localStorage.setItem=localStorage.set
localStorage.getItem=localStorage.get
const document={getElementById:id=>elements[id]??={}}
const ctx={document,localStorage}
vm.runInNewContext(fs.readFileSync('Crew.html','utf8').split('<script>')[1].split('</script>')[0],ctx)
const change=(id,value)=>elements[id].onchange({target:{value,checked:value,selectedIndex:value}})
change('member',3)
change('order',2)
change('items',true)
elements.critical.checked=true
elements.supply.checked=true
elements.critical.onchange()
assert(elements.report.innerHTML.includes('Requests a tonic'))
elements.supply.checked=false
elements.supply.onchange()
assert(elements.report.innerHTML.includes('Intercepts'))
change('member',0)
elements.save.onclick()
elements.reset.onclick()
elements.restore.onclick()
assert.equal(vm.runInNewContext('crew.join()',ctx),'3,0,2')
console.log(localStorage.get('pl.crew.trial.1'))
localStorage.set('pl.crew.trial.1','PLC1 0 0 0')
elements.restore.onclick()
assert.equal(vm.runInNewContext('crew.join()',ctx),'3,0,2')
