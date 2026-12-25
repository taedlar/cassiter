// Run against a fresh server. Uses only Node 22 built-ins.
import net from 'node:net'
import assert from 'node:assert/strict'
import {setTimeout as sleep} from 'node:timers/promises'

const port = Number(process.argv[2] || 4000)
const tcp = net.connect(port, '127.0.0.1')
const ws = new WebSocket('ws://127.0.0.1:' + (port+1))
ws.binaryType = 'arraybuffer'
let log = '', other = ''
ws.onmessage = ({data}) => { log += typeof data === 'string' ? data : Buffer.from(data).toString() }
tcp.on('data', b => { other += b.toString() })
async function until(check, step) {
    for (let i=0; i<100; ++i) {
        if (check()) return
        await sleep(15)
    }
    throw Error(step + '\nWebSocket: ' + log + '\nTCP: ' + other)
}
async function play(cmd, expected) {
    log = ''
    ws.send(cmd+'\n')
    await until(()=>log.includes(expected),cmd+' -> '+expected)
}
async function friend(cmd, expected) {
    other = ''
    tcp.write(cmd+'\n')
    await until(()=>other.includes(expected),cmd+' -> '+expected)
}
try {
    await until(()=>log.includes('your name') && other.includes('your name'),'welcome')
    await friend('Fin','Saltwake Quay')
    await play('FIN','taken')
    await play('Iris','@state Iris 4')
    await play('say ahoy','ahoy')
    await until(()=>other.includes('Iris says: ahoy'),'local chat')
    await play('give fin tonic','gives')
    await friend('i','2 tonic')
    await play('n','Beacon Stair')
    await play('u','needs all three')
    await play('say hush','hush')
    await play('tell Fin charts','To Fin')
    await until(()=>other.includes('whispers: charts'),'tell')
    assert(!other.includes('hush'))
    await play('e','Hall of Soundings')
    await play('search','HIGH flies')
    await play('w','Beacon Stair')
    await play('w','Bell Orchard')
    await play('ring low low low','sour')
    await play('ring high low mid','bell spark')
    await play('s','Tinsmith')
    await play('s','Sexton')
    await friend('w','Tinsmith')
    await friend('s','Sexton')
    await play('a','16/20')
    await friend('a','GUARD now')
    await play('g','parries')
    await play('a','ember spark')
    await until(()=>other.includes('ember spark'),'shared kill')
    await play('e','Brine Flats')
    await play('search','verdigris')
    await play('e','Whalefall')
    await play('open','blue spark')
    await play('n','Market')
    await play('buy','steaming')
    await play('w','Quay')
    await play('rest','24/24')
    await play('w','Tinsmith')
    await play('forge','sabre')
    await play('e','Quay')
    await play('n','Stair')
    await play('up','Velvet Moth')
    await play('a','35/42')
    await play('a','GUARD now')
    await play('g','20/42')
    await play('drink','24/24')
    await play('a','13/42')
    await play('a','GUARD now')
    await play('g','lens is free')
    await play('light','FIRST LIGHT')
    await until(()=>other.includes('new Keeper'),'world broadcast')
    await play('d','Stair')
    await play('s','Quay')
    await play('talk','Keeper Iris')
    if (process.argv.includes('--save')) {
        await play('save','resume ')
        const code = log.match(/resume ([0-9a-f]{24})/)[1]
        ws.close()
        await until(()=>other.includes('Iris slips') || ws.readyState===3,'disconnect')
        const reconnect = net.connect(port,'127.0.0.1')
        let restored = ''
        reconnect.on('data', b=>{restored+=b.toString()})
        try {
            await until(()=>restored.includes('your name'),'reconnect')
            reconnect.write('resume '+code+'\n')
            await until(()=>restored.includes('Welcome, Iris'),'restore')
            reconnect.write('i\n')
            await until(()=>restored.includes('Tin sabre'),'restored gear')
            reconnect.write('talk\n')
            await until(()=>restored.includes('Keeper Iris'),'restored quest')
            console.log('PASS: checkpoint restored on a new connection')
        } finally { reconnect.destroy() }
    }
    console.log('PASS: TCP + WebSocket, social, co-op, crafting, full beacon quest')
} finally {
    tcp.destroy()
    ws.close()
}
