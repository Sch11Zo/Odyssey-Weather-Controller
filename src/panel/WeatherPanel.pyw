from pathlib import Path
import os,time,json,sys
from PySide6.QtCore import Qt,QTimer,QPointF,QSize,QUrl
from PySide6.QtGui import QFont,QPixmap,QIcon,QPainter,QPen,QColor,QPainterPath,QDesktopServices
from PySide6.QtWidgets import (QApplication,QWidget,QFrame,QLabel,QPushButton,QSlider,QComboBox,QSpinBox,QVBoxLayout,QHBoxLayout,QGridLayout,QStackedWidget,QMessageBox,QInputDialog,QButtonGroup,QSizePolicy,QToolButton)
ROOT=Path(sys.executable if getattr(sys, "frozen", False) else __file__).resolve().parent
ASSETS=Path(getattr(sys, "_MEIPASS", str(ROOT)))
TRANSLATIONS = {'Controle climático externo • v0.23': 'External weather control • v0.23', 'Aguardando jogo...': 'Waiting for game...', 'Inicializar controles': 'Initialize controls', 'Intensidades manuais': 'Manual intensities', 'Chuva': 'Rain', 'Vento': 'Wind', 'Neblina': 'Fog', 'Aplicar intensidades': 'Apply intensities', 'Predefinições': 'Presets', 'Tempo seco': 'Dry weather', 'Chuva leve': 'Light rain', 'Chuva intensa': 'Heavy rain', 'Tempestade': 'Storm', 'Neblina intensa': 'Dense fog', 'Minhas predefinições': 'My presets', 'Salvar atual': 'Save current', 'Aplicar': 'Apply', 'Excluir': 'Delete', 'Modo automático / transições': 'Automatic mode / transitions', 'Transição (segundos)': 'Transition (seconds)', 'Cada condição (segundos)': 'Each condition (seconds)', 'Iniciar ciclo automático': 'Start automatic cycle', 'Parar tudo / clima natural': 'Stop all / natural weather', 'Volte ao jogo após enviar um comando. F10 cancela os efeitos.\nNeblina manual: limite de teste de 30 minutos.': 'Return to the game after sending a command. F10 cancels effects.\nManual fog: 30-minute test limit.', 'Salvar preferências': 'Save preferences', 'A transição não pode superar a duração da condição.': 'Transition cannot exceed condition duration.', 'Erro ao salvar': 'Save error', 'Preferências salvas.': 'Preferences saved.', 'Fechar sem salvar?': 'Close without saving?', 'Nova predefinição': 'New preset', 'Nome:': 'Name:', 'Substituir a predefinição existente?': 'Replace the existing preset?', 'Excluir esta predefinição?': 'Delete this preset?', 'Abra o jogo com o ASI v0.20 instalado.': 'Open the game with ASI v0.20 installed.', 'Há um comando aguardando confirmação. Volte ao jogo ou use Parar tudo.': 'A command is awaiting confirmation. Return to the game or use Stop all.', 'A transição deve ser menor ou igual à duração da condição.': 'Transition must not exceed condition duration.', 'Erro ao enviar': 'Command error', 'Comando enviado. Volte ao jogo para aplicar.': 'Command sent. Return to the game to apply.', 'Solicitando interrupção...': 'Requesting stop...', 'Nova sessão detectada. Inicialize os controles.': 'New session detected. Initialize controls.', 'Controles inicializados.': 'Controls initialized.', 'Intensidades aceitas pelo mod.': 'Intensities accepted by the mod.', 'Ciclo automático iniciado.': 'Automatic cycle started.', 'Efeitos desativados.': 'Effects disabled.', 'Proteção: controles não estão estáveis. Tente novamente no jogo.': 'Protection: controls are not stable. Try again in the game.', 'Comando cancelado.': 'Command cancelled.', 'Comando substituído.': 'Command replaced.', 'Aguardando jogo / status v0.20 atualizado...': 'Waiting for game / fresh v0.20 status...', 'Sim': 'Yes', 'Não': 'No'}

TRANSLATIONS.update({'Créditos':'Credits','Controles disponíveis.':'Controls available.','Clima':'Weather','Automático e ajustes':'Automatic & settings','Volte ao jogo para aplicar. F10 cancela os efeitos.':'Return to the game to apply. F10 cancels effects.','Ajuste as intensidades na aba Clima antes de salvar.':'Adjust intensities on the Weather tab before saving.','Neblina manual: limite de teste de 30 minutos.':'Manual fog: 30-minute test limit.'})


class Var:
    def __init__(self,w):self.w=w
    def get(self):return self.w.value() if isinstance(self.w,(QSlider,QSpinBox)) else self.w.currentText() if isinstance(self.w,QComboBox) else self.w.text()
    def set(self,x):
        if isinstance(self.w,(QSlider,QSpinBox)):self.w.setValue(int(x))
        elif isinstance(self.w,QComboBox):self.w.setCurrentText(str(x)) if x else self.w.setCurrentIndex(-1)
        else:self.w.setText(str(x))
class Combo(QComboBox):
    def configure(self,values):self.clear();self.addItems(values)
class Dialogs:
    def showwarning(self,title,msg):QMessageBox.warning(QApplication.activeWindow(),title,msg)
    def showerror(self,title,msg):QMessageBox.critical(QApplication.activeWindow(),title,msg)
    def showinfo(self,title,msg):QMessageBox.information(QApplication.activeWindow(),title,msg)
    def askyesno(self,title,msg):return QMessageBox.question(QApplication.activeWindow(),title,msg)==QMessageBox.StandardButton.Yes
class InputDialog:
    def askstring(self,title,msg,parent=None):
        val,ok=QInputDialog.getText(parent,title,msg);return val if ok else None
messagebox=Dialogs();simpledialog=InputDialog()
class Banner(QWidget):
    def __init__(self):
        super().__init__();self.pix=QPixmap(str(ASSETS/'OdysseyBanner.png'));self.setFixedHeight(85)
    def paintEvent(self,event):
        p=QPainter(self);p.setRenderHint(QPainter.RenderHint.SmoothPixmapTransform)
        if not self.pix.isNull():p.drawPixmap(self.rect(),self.pix)
        else:p.fillRect(self.rect(),QColor('#102331'));p.setPen(QColor('#e5c281'));p.setFont(QFont('Georgia',23));p.drawText(self.rect(),Qt.AlignmentFlag.AlignCenter,'ODYSSEY WEATHER CONTROLLER')

def weather_icon(kind):
    pix=QPixmap(28,28);pix.fill(Qt.GlobalColor.transparent);p=QPainter(pix);p.setRenderHint(QPainter.RenderHint.Antialiasing);pen=QPen(QColor('#d5b774'),1.7);pen.setCapStyle(Qt.PenCapStyle.RoundCap);p.setPen(pen)
    if kind=='sun':
        p.drawEllipse(9,9,10,10)
        for x,y,a,b in [(14,2,14,6),(14,22,14,26),(2,14,6,14),(22,14,26,14),(5,5,8,8),(20,20,23,23),(5,23,8,20),(20,8,23,5)]:p.drawLine(x,y,a,b)
    elif kind in ('rain','heavy','storm'):
        path=QPainterPath(QPointF(6,16));path.cubicTo(0,14,3,7,9,8);path.cubicTo(9,0,21,1,21,9);path.cubicTo(29,8,29,16,22,16);path.lineTo(6,16);p.drawPath(path)
        p.setPen(QPen(QColor('#74c9f4'),1.8));
        if kind=='storm':p.drawLine(15,17,10,22);p.drawLine(10,22,15,22);p.drawLine(15,22,11,27)
        else:
            for x in ([9,18] if kind=='rain' else [7,14,21]):p.drawLine(x,19,x-2,24)
    elif kind in ('fog','wind'):
        for y,a,b in [(7,5,23),(13,2,26),(19,5,23),(25,9,19)]:p.drawLine(a,y,b,y)
    elif kind=='settings':
        p.drawEllipse(4,4,20,20);p.drawLine(14,7,14,14);p.drawLine(14,14,20,14)
    else:
        for y,x in [(7,9),(14,19),(21,12)]:p.drawLine(3,y,25,y);p.drawEllipse(x-3,y-3,6,6)
    p.end();return QIcon(pix)

def dark_caption(widget):
    if sys.platform != 'win32':return
    try:
        import ctypes
        value=ctypes.c_int(1)
        for attr in (20,19):
            if ctypes.windll.dwmapi.DwmSetWindowAttribute(ctypes.c_void_p(int(widget.winId())),attr,ctypes.byref(value),ctypes.sizeof(value))==0:break
    except (OSError,AttributeError,ValueError):pass

class Panel(QWidget):
    def __init__(self):
        super().__init__();self.setWindowTitle('Odyssey Weather Controller • 1.0');self.setWindowIcon(QIcon(str(ASSETS/'Odyssey.ico')));self.resize(900,630);self.setMinimumSize(860,600)
        self.session=None;self.pending=None;self.last_id=0;self.data={};self.prefs=self.load_prefs();self.custom=self.prefs['presets'];self.lang=self.prefs['language'];self.localized=[];self._allow_close=False
        self.setStyleSheet(STYLE);main=QVBoxLayout(self);main.setContentsMargins(14,12,14,12);main.setSpacing(9)
        header=QFrame(objectName='header');h=QHBoxLayout(header);h.setContentsMargins(0,0,0,0);banner=Banner();h.addWidget(banner);main.addWidget(header)
        status=QFrame(objectName='status');sl=QHBoxLayout(status);sl.setContentsMargins(8,5,8,5);sl.setSpacing(8);self.status_labels=[];
        for i in range(4):
            label=QLabel();label.setAlignment(Qt.AlignmentFlag.AlignCenter);label.setObjectName('statusText');sl.addWidget(label,1);self.status_labels.append(label)
            if i<3:
                sep=QFrame();sep.setFrameShape(QFrame.Shape.VLine);sep.setStyleSheet('color:#35505e;');sl.addWidget(sep)
        main.addWidget(status)
        body=QHBoxLayout();body.setSpacing(12);main.addLayout(body,1);side=QFrame(objectName='side');side.setFixedWidth(184);nav=QVBoxLayout(side);nav.setContentsMargins(8,10,8,10);nav.setSpacing(6);body.addWidget(side);self.stack=QStackedWidget();body.addWidget(self.stack,1);group=QButtonGroup(self);group.setExclusive(True)
        for i,(key,mark) in enumerate([('Clima','◈'),('Minhas predefinições','▤'),('Automático e ajustes','↻')]):
            btn=self.btn(key,lambda checked=False,i=i:self.stack.setCurrentIndex(i),'nav');btn.setCheckable(True);group.addButton(btn);nav.addWidget(btn);btn.setChecked(i==0)
        nav.addStretch();ornament=QLabel();ornament.setPixmap(QPixmap(str(ASSETS/'OdysseySidebar.png')).scaledToWidth(150,Qt.TransformationMode.SmoothTransformation));ornament.setAlignment(Qt.AlignmentFlag.AlignCenter);ornament.setStyleSheet('background:transparent;border:0;');ornament.setFixedHeight(135);nav.addWidget(ornament);version=QLabel('C I N E M A T I C  /  1.0');version.setObjectName('subtitle');nav.addWidget(version);credit=QLabel("Created by Sch11Zo");credit.setObjectName("subtitle");credit.setAlignment(Qt.AlignmentFlag.AlignCenter);nav.addWidget(credit)
        climate=QWidget();cl=QVBoxLayout(climate);cl.setContentsMargins(0,0,0,0);cl.setSpacing(10);self.stack.addWidget(climate)
        manual,ml=self.card('Intensidades manuais');cl.addWidget(manual,0);self.values=[]
        for key,initial in zip(('Chuva','Vento','Neblina'),self.prefs['levels']):
            row=QHBoxLayout();lbl=self.label(key);lbl.setFixedWidth(80);row.addWidget(lbl);s=QSlider(Qt.Orientation.Horizontal);s.setRange(0,100);s.setMinimumHeight(26);s.setValue(initial);row.addWidget(s,1);num=QLabel(f'{initial}%');num.setObjectName('value');num.setFixedSize(62,28);num.setAlignment(Qt.AlignmentFlag.AlignCenter);row.addWidget(num);s.valueChanged.connect(lambda x,n=num:n.setText(f'{x}%'));self.values.append(Var(s));ml.addLayout(row)
        ml.addWidget(self.btn('Aplicar intensidades',lambda:self.send(2),'gold'))
        presets,pl=self.card('Predefinições');cl.addWidget(presets,0);grid=QGridLayout();grid.setSpacing(7);pl.addLayout(grid)
        for i,(key,vals) in enumerate([('Tempo seco',(0,0,0)),('Chuva leve',(25,50,50)),('Chuva intensa',(80,60,25)),('Tempestade',(100,100,100)),('Neblina intensa',(0,10,100))]):grid.addWidget(self.btn(key,lambda checked=False,v=vals:self.preset(v),'preset'),0,i)
        cl.addStretch();custom=QWidget();cu=QVBoxLayout(custom);cu.setContentsMargins(0,0,0,0);self.stack.addWidget(custom);c,layout=self.card('Minhas predefinições');cu.addWidget(c);self.custombox=Combo();self.custombox.addItems(sorted(self.custom));self.selected=Var(self.custombox);layout.addWidget(self.custombox);actions=QHBoxLayout();layout.addLayout(actions)
        for key,fn in [('Salvar atual',self.save_custom),('Aplicar',self.apply_custom),('Excluir',self.delete_custom)]:actions.addWidget(self.btn(key,fn,'gold' if key=='Salvar atual' else ''))
        tip=self.label('Ajuste as intensidades na aba Clima antes de salvar.');tip.setWordWrap(True);layout.addWidget(tip);cu.addStretch()
        config=QWidget();co=QVBoxLayout(config);co.setContentsMargins(0,0,0,0);self.stack.addWidget(config);c,layout=self.card('Modo automático / transições');co.addWidget(c)
        for key,val,lo,hi,attr in [('Transição (segundos)',self.prefs['transition'],5,120,'trans'),('Cada condição (segundos)',self.prefs['cycle'],20,1800,'cycle')]:
            row=QHBoxLayout();row.addWidget(self.label(key));row.addStretch();spin=QSpinBox();spin.setRange(lo,hi);spin.setValue(val);spin.setFixedWidth(100);row.addWidget(spin);setattr(self,attr,Var(spin));layout.addLayout(row)
        layout.addWidget(self.btn('Iniciar ciclo automático',lambda:self.send(3),'blue'));layout.addWidget(self.label('Neblina manual: limite de teste de 30 minutos.'));co.addStretch()
        self.info=Var(QLabel());self.info.w.setWordWrap(True);self.info.w.setMinimumHeight(28);main.addWidget(self.info.w)
        footer=QHBoxLayout();footer.addWidget(self.btn('Inicializar controles',lambda:self.send(1),'gold'));footer.addWidget(self.btn('Parar tudo / clima natural',lambda:self.send(4),'stop'));main.addLayout(footer)
        bottom=QHBoxLayout();bottom.addWidget(QLabel('Idioma / Language'));self.language=QComboBox();self.language.addItems(['Português','English']);self.language.setCurrentText('English' if self.lang=='en' else 'Português');bottom.addWidget(self.language);bottom.addStretch();bottom.addWidget(self.btn('Créditos',self.about));bottom.addWidget(self.btn('Salvar preferências',lambda:self.save_prefs(True)));main.addLayout(bottom);self.language.currentTextChanged.connect(self.change_language)
        self.update_language();self.timer=QTimer(self);self.timer.timeout.connect(self.refresh);self.timer.start(600);self.refresh()
    def label(self,key):
        w=QLabel(self.t(key));w.setMinimumHeight(20);self.localized.append((w,key));return w
    def btn(self,key,fn,style=''):
        w=QToolButton() if style=='preset' else QPushButton();w.setText(self.t(key));w.setObjectName(style);w.setMinimumHeight(66 if style=='preset' else 34);
        if style=='preset':w.setToolButtonStyle(Qt.ToolButtonStyle.ToolButtonTextUnderIcon);w.setIconSize(QSize(28,28));w.setMinimumWidth(0)
        w.setSizePolicy(QSizePolicy.Policy.Expanding if style=='preset' else QSizePolicy.Policy.Preferred,QSizePolicy.Policy.Fixed);w.clicked.connect(fn);w.setCursor(Qt.CursorShape.PointingHandCursor);self.localized.append((w,key));icons={'Tempo seco':'sun','Chuva leve':'rain','Chuva intensa':'heavy','Tempestade':'storm','Neblina intensa':'fog','Clima':'sliders','Minhas predefinições':'sliders','Automático e ajustes':'settings'};
        if key in icons:w.setIcon(weather_icon(icons[key]))
        return w
    def open_profile(self):
        if not QDesktopServices.openUrl(QUrl("https://www.nexusmods.com/profile/Sch11Zo")):
            QMessageBox.warning(self, self.t("Créditos"), "https://www.nexusmods.com/profile/Sch11Zo")
    def open_reference(self):
        url="https://www.nexusmods.com/assassinscreedodyssey/mods/514"
        if not QDesktopServices.openUrl(QUrl(url)):
            QMessageBox.warning(self, self.t("Créditos"), url)
    def about(self):
        author='Sch11Zo'
        if self.lang=='en':
            msg=f'Odyssey Weather Controller v1.0\nCinematic Final Edition\n\nAuthor / project: {author}\nDevelopment assisted by ChatGPT (OpenAI).\nInterface: PySide6 / Qt.\nInitial technical reference: Atmospheric Greece - Dark Weather Overhaul by Mixitricksi. Permission to publish granted.\n\nUnofficial mod for Assassin’s Creed Odyssey. Not affiliated with Ubisoft.'
        else:
            msg=f'Odyssey Weather Controller v1.0\nCinematic Final Edition\n\nAutor / projeto: {author}\nDesenvolvimento com assistência do ChatGPT (OpenAI).\nInterface: PySide6 / Qt.\nReferência técnica inicial: Atmospheric Greece - Dark Weather Overhaul, de Mixitricksi. Publicação autorizada pelo autor.\n\nMod não oficial para Assassin’s Creed Odyssey. Sem vínculo com a Ubisoft.'
        box=QMessageBox(self);box.setWindowTitle(self.t('Créditos'));box.setTextFormat(Qt.TextFormat.PlainText);box.setText(msg);box.setIcon(QMessageBox.Icon.Information);box.setStandardButtons(QMessageBox.StandardButton.Ok);profile=box.addButton("Visit Nexus Mods profile" if self.lang=="en" else "Visitar perfil no Nexus Mods", QMessageBox.ButtonRole.ActionRole);profile.clicked.connect(self.open_profile);reference=box.addButton("Technical reference" if self.lang=="en" else "Referência técnica", QMessageBox.ButtonRole.ActionRole);reference.clicked.connect(self.open_reference);box.exec()
    def status_update(self,ready=None,active=None,automatic=False):
        connected=ready is not None
        en=self.lang=='en'
        labels=[('●  Connected' if en else '●  Conectado') if connected else ('●  Offline' if en else '●  Desconectado'),('Ready: ' if en else 'Prontos: ')+(str(ready)+'/3' if connected else '—'),('Active: ' if en else 'Ativos: ')+(str(active)+'/3' if connected else '—'),('Auto: ' if en else 'Auto: ')+(self.t('Sim' if automatic else 'Não') if connected else '—')]
        colors=['#99e8b7' if connected else '#efadad','#e6c785' if ready==3 else '#b7c5cf','#85d4f4' if active else '#b7c5cf','#99e8b7' if automatic else '#b7c5cf']
        for w,txt,color in zip(self.status_labels,labels,colors):w.setText(txt);w.setStyleSheet('color:'+color+';background:transparent;')
    def card(self,key):
        w=QFrame(objectName='card');l=QVBoxLayout(w);l.setContentsMargins(14,10,14,12);l.setSpacing(9);title=self.label(key);title.setObjectName('section');title.setMinimumHeight(25);l.addWidget(title);return w,l
    def t(self,text):return TRANSLATIONS.get(text,text) if self.lang=='en' else text
    def update_language(self):
        for w,key in self.localized:
            txt=self.t(key);w.setText(txt.replace(' ','\n',1) if isinstance(w,QToolButton) else txt.replace('&','&&') if isinstance(w,QPushButton) else txt)
    def change_language(self,*_):
        self.lang='en' if self.language.currentText()=='English' else 'pt';self.update_language()
        try:
            d=self.load_prefs();d['language']=self.lang;tmp=ROOT/'OdysseyWeather.preferences.tmp';tmp.write_text(json.dumps(d,ensure_ascii=False,indent=2),encoding='utf-8');os.replace(tmp,ROOT/'OdysseyWeather.preferences.json')
        except OSError as e:messagebox.showerror(self.t('Erro ao salvar'),str(e))
        self.info.set('');self.refresh()
    def closeEvent(self,event):
        if self.save_prefs() or messagebox.askyesno('Odyssey',self.t('Fechar sem salvar?')):event.accept()
        else:event.ignore()
    @staticmethod
    def load_prefs():
        default={'levels':[25,50,50],'transition':15,'cycle':30,'presets':{},'language':'pt'}
        def valid(v):return isinstance(v,list) and len(v)==3 and all(type(x) is int and 0<=x<=100 for x in v)
        try:
            d=json.loads((ROOT/'OdysseyWeather.preferences.json').read_text(encoding='utf-8'))
            if d.get('language') in ('pt','en'):default['language']=d['language']
            if valid(d.get('levels')):default['levels']=d['levels']
            tr,cy=d.get('transition'),d.get('cycle')
            if type(tr) is int and type(cy) is int and 5<=tr<=120 and 20<=cy<=1800 and tr<=cy:default.update(transition=tr,cycle=cy)
            if isinstance(d.get('presets'),dict):default['presets']={k:v for k,v in d['presets'].items() if isinstance(k,str) and 0<len(k)<=60 and valid(v)}
        except (OSError,ValueError,TypeError,AttributeError):pass
        return default
    def save_prefs(self,notify=False):
        tr,cy=int(self.trans.get()),int(self.cycle.get())
        if tr>cy:messagebox.showwarning('Odyssey',self.t('A transição não pode superar a duração da condição.'));return False
        d={'levels':[v.get() for v in self.values],'transition':tr,'cycle':cy,'presets':self.custom,'language':self.lang}
        try:
            tmp=ROOT/'OdysseyWeather.preferences.tmp';tmp.write_text(json.dumps(d,ensure_ascii=False,indent=2),encoding='utf-8');os.replace(tmp,ROOT/'OdysseyWeather.preferences.json')
        except OSError as e:messagebox.showerror(self.t('Erro ao salvar'),str(e));return False
        if notify:self.info.set(self.t('Preferências salvas.'))
        return True
    def save_custom(self):
        name=simpledialog.askstring(self.t('Nova predefinição'),self.t('Nome:'),parent=self)
        if not name or not name.strip():return
        name=name.strip()[:60]
        if name in self.custom and not messagebox.askyesno('Odyssey',self.t('Substituir a predefinição existente?')):return
        self.custom[name]=[v.get() for v in self.values];self.custombox.configure(values=sorted(self.custom));self.selected.set(name);self.save_prefs(True)
    def apply_custom(self):
        if self.selected.get() in self.custom:self.preset(self.custom[self.selected.get()])
    def delete_custom(self):
        name=self.selected.get()
        if name in self.custom and messagebox.askyesno('Odyssey',self.t('Excluir esta predefinição?')):
            del self.custom[name];self.selected.set('');self.custombox.configure(values=sorted(self.custom));self.save_prefs(True)
    def preset(self,vals):
        for v,x in zip(self.values,vals):v.set(x)
        self.send(2)
    def send(self,action):
        if not self.session or not self.data:messagebox.showwarning('Odyssey',self.t('Abra o jogo com o ASI v0.20 instalado.'));return
        if self.pending and action!=4:messagebox.showinfo('Odyssey',self.t('Há um comando aguardando confirmação. Volte ao jogo ou use Parar tudo.'));return
        tr,cy=int(self.trans.get()),int(self.cycle.get())
        if action in (2,3) and tr>cy:messagebox.showwarning('Odyssey',self.t('A transição deve ser menor ou igual à duração da condição.'));return
        self.last_id=max(time.time_ns()//1000,self.last_id+1,int(self.data.get('CommandDone','0'))+1)
        if action in (1,4) and tr>cy:tr,cy=15,30
        vals=[self.session,self.last_id,action,*[v.get() for v in self.values],tr,cy]
        try:
            tmp=ROOT/'OdysseyWeather.command.tmp';tmp.write_text(' '.join(map(str,vals))+'\n',encoding='ascii');os.replace(tmp,ROOT/'OdysseyWeather.command')
        except OSError as e:messagebox.showerror(self.t('Erro ao enviar'),str(e));return
        self.pending=self.last_id;self.info.set(self.t('Comando enviado. Volte ao jogo para aplicar.') if action!=4 else self.t('Solicitando interrupção...'))
    def refresh(self):
        p=ROOT/'OdysseyWeather.status'
        try:
            if time.time()-p.stat().st_mtime>5:raise ValueError('stale')
            d=dict(line.split('=',1) for line in p.read_text(encoding='ascii').splitlines() if '=' in line)
            sid=int(d['Session']);done=int(d['CommandDone']);result=d['CommandResult']
            new_session=self.session!=sid
            if new_session:self.pending=None
            self.session=sid;self.data=d
            ready=sum(d.get(k)=='1' for k in ['Ready','WindReady','FogReady']);active=sum(d.get(k)=='1' for k in ['Enabled','WindEnabled','FogEnabled'])
            self.status_update(ready,active,d.get('Automatic')=='1')
            if new_session:self.info.set(self.t('Controles disponíveis.' if ready==3 else 'Nova sessão detectada. Inicialize os controles.'))
            if not self.pending and ready==3 and self.info.get()==self.t('Nova sessão detectada. Inicialize os controles.'):self.info.set(self.t('Controles disponíveis.'))
            if not self.pending and active:self.info.set(('Targets: rain ' if self.lang=='en' else 'Alvos: chuva ')+d.get('RainLevelPercent','?')+('% • wind ' if self.lang=='en' else '% • vento ')+d.get('WindLevelPercent','?')+('% • fog ' if self.lang=='en' else '% • neblina ')+d.get('FogLevelPercent','?')+'%')
            if self.pending and done==self.pending:
                self.pending=None;self.info.set({'READY':self.t('Controles inicializados.'),'APPLIED':self.t('Intensidades aceitas pelo mod.'),'AUTO_ON':self.t('Ciclo automático iniciado.'),'STOPPED':self.t('Efeitos desativados.'),'NOT_READY':self.t('Proteção: controles não estão estáveis. Tente novamente no jogo.'),'CANCELLED':self.t('Comando cancelado.')}.get(result,result))
            if self.pending and done>self.pending:self.pending=None;self.info.set(self.t('Comando substituído.'))
        except (OSError,ValueError,KeyError):
            self.data={};self.status_update()
        

STYLE = """
QWidget { background:#0b1722; color:#e7edf5; font-family:'Segoe UI'; font-size:13px; }
QFrame#header {background:#102331;border:1px solid #294352;border-radius:10px;}
QFrame#header QLabel {background:transparent;}
QLabel#brand {font-family:Georgia; font-size:29px;font-weight:bold;color:#e9c781;}
QLabel#subtitle {font-size:10px;font-weight:bold;color:#c3a76e;}
QFrame#status {background:#142b39;border:1px solid #2e4b5b;border-radius:7px;}
QLabel#statusText {background:transparent;color:#a5e6cb;font-weight:600;min-height:23px;}
QFrame#side,QFrame#card {background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #152a37,stop:1 #0c1c27);border:1px solid #2e4354;border-radius:9px;}
QFrame#side QLabel,QFrame#card QLabel {background:transparent;}
QLabel#section {color:#e8c681;font-family:Georgia;font-size:16px;font-weight:bold;}
QLabel#value {color:#e9f4fc;border:1px solid #3d5669;border-radius:5px;padding:0px;}
QPushButton {background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #29485a,stop:1 #112532);border:1px solid #39576b;border-radius:6px;padding:7px 10px;color:#edf5fa;font-weight:500;}
QToolButton#preset {background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #29485a,stop:1 #112532);border:1px solid #39576b;border-radius:7px;padding:3px;color:#edf5fa;font-size:11px;}
QToolButton#preset:hover {background:#2c4d62;border-color:#d6b574;}
QToolButton#preset:pressed {background:#162938;}
QPushButton:hover {background:#2c4d62;border-color:#6ca7c7;}
QPushButton:pressed {background:#152635;}
QPushButton#gold {background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #68583b,stop:1 #2d2c26);border-color:#caa768;color:#ffe2a3;font-weight:600;}
QPushButton#gold:hover {background:#79613b;}
QPushButton#blue {background:#204d68;border-color:#5899be;}
QPushButton#stop {background:#382830;border-color:#77515a;color:#f4cccc;}
QPushButton#stop:hover {background:#57333c;}
QPushButton#nav {text-align:left;padding:11px 7px;background:transparent;border:1px solid transparent;}
QPushButton#nav:checked {background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #75603a,stop:1 #262b2b);border-left:4px solid #efc779;border-color:#caa768;color:#ffe2a3;}
QPushButton#nav:hover {border-color:#667b87;}
QSlider {background:transparent;border:0;}
QSlider::groove:horizontal {height:8px;border-radius:4px;background:#263e50;}
QSlider::sub-page:horizontal {background:#409fd0;border-radius:4px;}
QSlider::handle:horizontal {background:#d6b574;border:1px solid #ffe1a1;width:17px;margin:-5px 0;border-radius:9px;}
QComboBox,QSpinBox,QLineEdit {background:#142a39;border:1px solid #3a586b;border-radius:5px;padding:5px 8px;color:#e8f2fb;}
QComboBox QAbstractItemView {background:#142a39;color:#e8f2fb;selection-background-color:#3c5970;}
QPushButton:focus,QComboBox:focus,QSpinBox:focus {border-color:#e5c281;}
"""
if __name__=='__main__':
    app=QApplication(sys.argv);app.setStyle('Fusion');panel=Panel();panel.show();dark_caption(panel);sys.exit(app.exec())
