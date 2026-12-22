/* Bound to a private Google Sheet. Deploy as Web app: execute as Me,
 * access Anyone. The device authenticates using a private token in POST body.
 * Do not publish/share the spreadsheet itself. One device per deployment.
 */
function setup() {
  const ss = SpreadsheetApp.getActiveSpreadsheet();
  if (!ss) throw new Error('Otwórz Apps Script z poziomu arkusza.');
  const props = PropertiesService.getScriptProperties();
  // Do not rotate an existing device token when setup is run again.
  if (!props.getProperty('DEVICE_TOKEN')) {
    props.setProperty('DEVICE_TOKEN',
      (Utilities.getUuid() + Utilities.getUuid()).replace(/-/g, ''));
  }
  if (!props.getProperty('PANEL_KEY')) {
    props.setProperty('PANEL_KEY', (Utilities.getUuid() + Utilities.getUuid()).replace(/-/g, ''));
  }
  props.setProperty('SHEET_ID', ss.getId());
  if (!props.getProperty('DEVICE_ID')) props.setProperty('DEVICE_ID', 'stm32h753');
  let control = ss.getSheetByName('Sterowanie');
  if (!control) {
    control = ss.insertSheet('Sterowanie');
    control.getRange('A1:F1').setValues([[
      'Urzadzenie', 'Przekaznik zadany (DEMO)', 'Potwierdzony (DEMO)',
      'Ostatni kontakt', 'Temperatura [C]', 'Status'
    ]]);
    control.getRange('A2').setValue(props.getProperty('DEVICE_ID'));
    control.getRange('B2').insertCheckboxes().setValue(false);
    control.getRange('C2').setValue('brak potwierdzenia');
    control.getRange('F2').setValue('DEMO - bez GPIO');
    control.getRange('D2').setNumberFormat('yyyy-mm-dd hh:mm:ss');
    control.getRange('E2').setNumberFormat('0.0');
    control.setFrozenRows(1);
    control.autoResizeColumns(1, 6);
  }
  if (!ss.getSheetByName('Pomiary')) {
    const log = ss.insertSheet('Pomiary');
    log.appendRow(['Czas serwera', 'Urzadzenie', 'Temperatura [C]',
      'Zadany DEMO', 'Potwierdzony DEMO', 'Id pomiaru']);
    log.setFrozenRows(1);
  }
}

function text_(value) {
  return ContentService.createTextOutput(value).setMimeType(ContentService.MimeType.TEXT);
}

function doGet() {
  return HtmlService.createHtmlOutputFromFile('Panel')
    .setTitle('Sandwitch • Panel zdalny')
    .addMetaTag('viewport', 'width=device-width, initial-scale=1');
}

// Separate browser key; never expose the firmware DEVICE_TOKEN to the page.
function panelSheet_(key) {
  const props = PropertiesService.getScriptProperties();
  const expected = props.getProperty('PANEL_KEY');
  if (!expected || typeof key !== 'string' || key !== expected)
    throw new Error('Nieprawidłowy klucz panelu.');
  return SpreadsheetApp.openById(props.getProperty('SHEET_ID'));
}

function getPanelState(key) {
  const ss = panelSheet_(key);
  const control = ss.getSheetByName('Sterowanie');
  const log = ss.getSheetByName('Pomiary');
  const v = control.getRange('A2:F2').getValues()[0];
  const count = Math.min(120, Math.max(0, log.getLastRow() - 1));
  const props = PropertiesService.getScriptProperties();
  const sensor = JSON.parse(props.getProperty('SIMPLE_SENSOR') || 'null');
  const port = sensor ? sensor.port : 1;
  const panel = readDashboard_(props);
  const history = count ? log.getRange(log.getLastRow() - count + 1, 1, count, 7).getValues()
    .filter(r => ((r[6] || 1) === (panel ? 1 : port)) && r[0] instanceof Date &&
      typeof r[2] === 'number' && Number.isFinite(r[2]))
    .map(r => [r[0].getTime(), r[2]]) : [];
  return {
    device: String(v[0]), desired: v[1] === true,
    ack: v[2] === 0 || v[2] === 1 ? v[2] : null,
    updated: v[3] instanceof Date ? v[3].getTime() : null,
    temperature: v[3] instanceof Date && typeof v[4] === 'number' && Number.isFinite(v[4]) ? v[4] : null,
    history: history,
    panel: panel, sensor: sensor, series: panel ? readSeries_(ss) : {}
  };
}

function setPanelRelay(key, enabled) {
  const ss = panelSheet_(key);
  if (typeof enabled !== 'boolean') throw new Error('Nieprawidłowy stan.');
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) throw new Error('Serwer zajęty. Spróbuj ponownie.');
  try {
    ss.getSheetByName('Sterowanie').getRange('B2').setValue(enabled);
    SpreadsheetApp.flush();
  } finally { lock.releaseLock(); }
  return getPanelState(key);
}

function doPost(e) {
  const p = e && e.parameter;
  const props = PropertiesService.getScriptProperties();
  const token = props.getProperty('DEVICE_TOKEN');
  const device = props.getProperty('DEVICE_ID');
  if (p && p.v === '2') {
    if (!token || !/^[0-9a-f]{64}$/i.test(token) || p.token !== token ||
        p.device !== device || !/^[A-Za-z0-9_-]{1,32}$/.test(p.device) ||
        !/^[0-9a-f]{32}$/.test(p.nonce || '')) return text_('ERROR:request');
    return updateDashboard_(props, p);
  }
  // Legacy devices omit the source fields and continue to send temperature P1.
  if (!p || !token || !/^[0-9a-f]{64}$/i.test(token) || p.token !== token ||
      p.device !== device || !/^[A-Za-z0-9_-]{1,32}$/.test(p.device) ||
      !/^[0-9a-f]{32}$/.test(p.nonce || '') || !/^[01]$/.test(p.relayAck || ''))
    return text_('ERROR:request');
  const selected = p.sensorPort !== undefined;
  const port = selected ? Number(p.sensorPort) : 1;
  const channels = selected ? Number(p.channels) : 1;
  const humidity = selected ? Number(p.humidity10) : 32767;
  const relay = selected ? Number(p.relayPort) : null;
  const temp = Number(p.temperature10);
  if (!/^-?\d{1,5}$/.test(p.temperature10 || '') ||
      (!selected && !within_(temp,-800,1500)) ||
      (selected && (!within_(port,1,20) || !within_(channels,1,3) ||
       !within_(relay,21,33) || !(within_(humidity,0,1000) || humidity === 32767) ||
       !(within_(temp,-32768,32767)) || (!(channels & 1) && temp !== 32767) ||
       (!(channels & 2) && humidity !== 32767)))) return text_('ERROR:measurement');
  const temperature = temp === 32767 ? null : temp/10;
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return text_('ERROR:busy');
  try {
    // A repeated POST must not add a second row or change its response.
    if (props.getProperty('LAST_NONCE') === p.nonce) {
      return text_(props.getProperty('LAST_REPLY') || 'ERROR:retry');
    }
    const ss = SpreadsheetApp.openById(props.getProperty('SHEET_ID'));
    const control = ss.getSheetByName('Sterowanie');
    const log = ss.getSheetByName('Pomiary');
    if (!control || !log || control.getRange('A2').getValue() !== device)
      return text_('ERROR:sheet');
    const desiredValue = control.getRange('B2').getValue();
    if (typeof desiredValue !== 'boolean') return text_('ERROR:checkbox');
    const desired = desiredValue ? 1 : 0;
    const ack = Number(p.relayAck);
    const now = new Date();
    control.getRange('C2:F2').setValues([[
      ack, now, temperature === null ? '' : temperature,
      ack === desired ? 'DEMO - potwierdzony' : 'DEMO - oczekiwanie na potwierdzenie'
    ]]);
    // Bounded history: roughly 25-28 hours at one sample per 10 seconds.
    if (log.getLastRow() >= 10001) log.deleteRows(2, 1000);
    if (temperature !== null)
      log.appendRow([now, device, temperature, desired, ack, p.nonce, port]);
    const reply = 'STM32CLOUD1:' + p.nonce + ':' + desired;
    props.setProperties({ LAST_NONCE: p.nonce, LAST_REPLY: reply, PANEL_MODE: '1',
      SIMPLE_SENSOR: JSON.stringify(selected ? {port, channels, relay,
        humidity: humidity === 32767 ? null : humidity/10} : null) });
    return text_(reply);
  } catch (error) {
    // No exception detail in a public endpoint response.
    return text_('ERROR:server');
  } finally {
    lock.releaseLock();
  }
}

function readDashboard_(props) {
  if (props.getProperty('PANEL_MODE') !== '2') return null;
  const snapshot = JSON.parse(props.getProperty('PORT_SNAPSHOT') || '{}');
  return {
    updated: snapshot.updated || 0, batch: !!snapshot.batch,
    ports: Object.values(snapshot.ports || {}).sort((a,b) => a[0] - b[0]),
    command: JSON.parse(props.getProperty('PORT_COMMAND') || 'null')
  };
}

function within_(value, low, high) {
  return Number.isInteger(value) && value >= low && value <= high;
}

// Rows are dot-terminated, with consecutive physical port numbers even for
// ports absent from the current hardware profile. Names use Windows-1250 hex.
function parseRows_(data, next, full) {
  if (typeof data !== 'string' || data.length > (full ? 33*192 : 1000) ||
      !/^[0-9a-f,.-]+\.$/.test(data) || !within_(next,1,33)) return null;
  const rows = [];
  for (const raw of data.slice(0,-1).split('.')) {
    const [port,mode,writable,name,second,...values] = raw.split(',');
    const p = Number(port), m = Number(mode);
    if (!/^\d{1,2}$/.test(port) || !within_(p,1,33) ||
        (rows.length && p !== rows[rows.length-1][0]+1)) return null;
    if (mode === '-1' && writable === undefined) {
      rows.push([p,-1]);
      continue;
    }
    if (!/^\d{1,2}$/.test(mode) || !within_(m,0,31) || !/^[01]$/.test(writable) ||
        !/^(?:[a-f0-9]{2}){0,30}$/.test(name) ||
        !/^(?:[a-f0-9]{2}){0,30}$/.test(second)) return null;
    const count = ({0:1,1:1,2:1,3:1,4:1,5:3,7:8,8:1,9:2,10:10,11:5,13:1})[m] || 0;
    const alarmCount = m === 9 ? 2 : (m === 2 || m === 3 ? 1 : 0);
    if (values.length !== count &&
        (values.length !== count+alarmCount || !values.slice(count).every(value => /^[012]$/.test(value))))
      return null;
    const extra = values.map((value,i) =>
      (m === 5 || m === 7) && i === count-1
        ? /^(?:[a-f0-9]{2}){0,6}$/.test(value) ? value : null
        : /^-?\d{1,10}$/.test(value) && within_(Number(value),-2147483648,4294967295) ? Number(value) : null
    );
    if (extra.includes(null)) return null;
    rows.push([p,m,Number(writable),name,second,...extra]);
  }
  return (rows[rows.length-1][0] % 33)+1 === next ? rows : null;
}

function readSeries_(ss) {
  const log = ss.getSheetByName('Historia portów');
  const count = log ? Math.min(480, Math.max(0, log.getLastRow()-1)) : 0;
  const series = {};
  if (!count) return series;
  const rows = log.getRange(log.getLastRow()-count+1,1,count,2).getValues();
  for (const [time, packed] of rows) {
    if (!(time instanceof Date) || !packed) continue;
    for (const [key,value] of Object.entries(JSON.parse(packed))) {
      if (!series[key]) series[key] = [];
      series[key].push([time.getTime(),value]);
    }
  }
  for (const key of Object.keys(series)) series[key] = series[key].slice(-120);
  return series;
}

function updateDashboard_(props, p) {
  const full = p.full === '1';
  let data = p.rows;
  if (full) {
    if (typeof data !== 'string' || data.length !== 33*192) return text_('ERROR:panel');
    const slots = data.match(/.{192}/g);
    if (!slots || !slots.every(row => /^[0-9a-f,-]+\.~*$/.test(row))) return text_('ERROR:panel');
    data = slots.map(row => row.replace(/~+$/,'')).join('');
  }
  const rows = parseRows_(data,Number(p.next),full);
  if (full && (!rows || rows.length !== 33)) return text_('ERROR:panel');
  const ack = Number(p.ack), result = Number(p.result);
  if (!rows || !/^\d{1,9}$/.test(p.ack) || !/^[0-4]$/.test(p.result) ||
      (ack === 0) !== (result === 0)) return text_('ERROR:panel');
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return text_('ERROR:busy');
  try {
    if (props.getProperty('LAST_NONCE_V2') === p.nonce)
      return text_(props.getProperty('LAST_REPLY_V2') || 'ERROR:retry');

    const now = Date.now();
    const snapshot = JSON.parse(props.getProperty('PORT_SNAPSHOT') || '{}');
    snapshot.updated = now;
    snapshot.batch = p.batch === '1';
    if (full || !snapshot.ports) snapshot.ports = {};
    for (const row of rows) {
      if (row[1] < 0) delete snapshot.ports[row[0]];
      else snapshot.ports[row[0]] = [...row,now];
    }
    const command = JSON.parse(props.getProperty('PORT_COMMAND') || 'null');
    let payload = '0';
    if (command && command.result === 0) {
      if (ack === command.id) {
        command.result = result;
        if (result !== 1 && within_(Number(p.failed),21,33)) command.port = Number(p.failed);
      } else if (command.expires <= now) command.result = 5;
      else {
        const commands = [command,...(command.remaining || [])];
        const encode = item => [command.id,item.operation,item.port,...item.values].join(',');
        if (commands.length === 1) payload = encode(command);
        else if (snapshot.batch) payload = 'B;' + commands.map(encode).join(';');
        else command.result = 3;
      }
    }

    const samples = {};
    for (const [port,mode,,,,temp,humidity] of rows) {
      if (![2,3,9].includes(mode)) continue;
      if (temp !== 32767) samples[port+'T'] = temp/10;
      if (mode === 9 && humidity !== 32767) samples[port+'H'] = humidity/10;
    }
    if (Object.keys(samples).length) {
      const ss = SpreadsheetApp.openById(props.getProperty('SHEET_ID'));
      let log = ss.getSheetByName('Historia portów');
      if (!log) {
        log = ss.insertSheet('Historia portów');
        log.appendRow(['Czas serwera', 'Pomiary', 'Id pomiaru']);
      }
      if (log.getLastRow() >= 10001) log.deleteRows(2,1000);
      log.appendRow([new Date(now),JSON.stringify(samples),p.nonce]);
    }
    const reply = 'STM32CLOUD2:' + p.nonce + ':' + payload;
    props.setProperties({
      PANEL_MODE: '2', PORT_SNAPSHOT: JSON.stringify(snapshot),
      PORT_COMMAND: JSON.stringify(command),
      LAST_NONCE_V2: p.nonce, LAST_REPLY_V2: reply
    });
    return text_(reply);
  } catch (error) {
    return text_('ERROR:server');
  } finally {
    lock.releaseLock();
  }
}

function validatePortCommand_({operation,port,values}) {
  if (!within_(port,21,33) || !within_(operation,1,4) || !Array.isArray(values))
    throw new Error('Nieprawidłowe polecenie.');
  const valid = operation === 1 ? values.length === 1 && within_(values[0],0,1)
    : operation === 2 ? values.length === 1 && within_(values[0],0,100)
    : operation === 3 ? values.length === 3 && within_(values[0],-32768,32766) &&
      within_(values[1],0,32766) && within_(values[2],0,5999)
    : values.length === 9 && within_(values[0],0,127) &&
      values.slice(1).every(v => within_(v,0,86400));
  if (!valid) throw new Error('Nieprawidłowa wartość ustawienia.');

}

function queuePortCommand(key, operation, port, values) {
  return queuePortCommands(key,[{operation,port,values}]);
}

function queuePortCommands(key, changes) {
  panelSheet_(key);
  if (!Array.isArray(changes) || changes.length < 1 || changes.length > 13 ||
      changes.some(change => !change || typeof change !== 'object') ||
      new Set(changes.map(change => change.port)).size !== changes.length)
    throw new Error('Nieprawidłowy zestaw poleceń.');
  changes.forEach(validatePortCommand_);
  const props = PropertiesService.getScriptProperties();
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) throw new Error('Serwer zajęty. Spróbuj ponownie.');
  try {
    const dashboard = readDashboard_(props);
    const now = Date.now();
    const current = dashboard && dashboard.command;
    if (current && !current.result && current.expires > now)
      throw new Error('Poprzednie polecenie czeka jeszcze na odpowiedź.');
    if (changes.length > 1 && !(dashboard && dashboard.batch))
      throw new Error('Zbiorczy zapis wymaga aktualnego firmware Sandwitcha.');
    const id = Number(props.getProperty('PORT_COMMAND_ID') || 0) % 999999999 + 1;
    const commands = changes.map(({operation,port,values}) => {
      const row = dashboard && dashboard.ports.find(candidate => candidate[0] === port);
      if (!row || now-row[row.length-1] > 15*60000 || row[1] !== [null,0,1,11,10][operation] ||
          (operation <= 2 && !row[2])) throw new Error('Port P'+port+' jest niedostępny w tym trybie.');
      return {id,operation,port,values};
    });
    const first = commands.shift();
    const command = {...first, remaining:commands, result:0, expires:now+15*60000};
    props.setProperties({PORT_COMMAND_ID:String(id), PORT_COMMAND:JSON.stringify(command)});
    return command;
  } finally {
    lock.releaseLock();
  }
}
