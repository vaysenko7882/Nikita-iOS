// Kromka — native iPhone host. Game rules, geometry, controls and rendering are in Game/.
#define GLES_SILENCE_DEPRECATION 1
#include "../Game/Engine.hpp"
#import <UIKit/UIKit.h>
#import <GLKit/GLKit.h>
#import <AVFoundation/AVFoundation.h>
#import <QuartzCore/QuartzCore.h>

static NSString *KRString(const std::string &text) {
    return [[NSString alloc] initWithBytes:text.data() length:text.size() encoding:NSUTF8StringEncoding] ?: @"";
}

@interface KRSurface : GLKView
@property(nonatomic,copy) void (^input)(NSSet<UITouch *> *, NSInteger);
@end
@implementation KRSurface
- (void)touchesBegan:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { if (self.input) self.input(t,0); }
- (void)touchesMoved:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { if (self.input) self.input(t,1); }
- (void)touchesEnded:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { if (self.input) self.input(t,2); }
- (void)touchesCancelled:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { if (self.input) self.input(t,3); }
@end

@interface KRController : UIViewController <GLKViewDelegate>
- (void)suspendGame;
- (void)activateGame;
@end
@implementation KRController {
    kr::Engine _game;
    EAGLContext *_gl;
    CADisplayLink *_clock;
    CFTimeInterval _lastTime;
    NSMutableDictionary<NSString *,AVAudioPlayer *> *_effects;
    AVAudioPlayer *_track;
    NSString *_trackName;
    AVSpeechSynthesizer *_reader;
    UIImpactFeedbackGenerator *_haptic;
    NSURL *_saveURL;
    NSString *_base;
    BOOL _active;
}
- (BOOL)prefersStatusBarHidden { return YES; }
- (BOOL)prefersHomeIndicatorAutoHidden { return YES; }
- (UIRectEdge)preferredScreenEdgesDeferringSystemGestures { return UIRectEdgeBottom; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations { return UIInterfaceOrientationMaskLandscape; }
- (void)loadView {
    _gl=[[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
    if (!_gl) { self.view=[UIView new]; return; }
    KRSurface *surface=[[KRSurface alloc] initWithFrame:CGRectZero context:_gl];
    surface.delegate=self;
    surface.drawableColorFormat=GLKViewDrawableColorFormatRGBA8888;
    surface.drawableDepthFormat=GLKViewDrawableDepthFormat24;
    surface.enableSetNeedsDisplay=NO;
    surface.multipleTouchEnabled=YES;
    surface.opaque=YES;
    __weak KRController *owner=self;
    surface.input=^(NSSet<UITouch *> *touches, NSInteger phase) {
        KRController *strong=owner;
        if (!strong || !strong->_game.ready) return;
        CGFloat unit=414.0/MAX(1.0,CGRectGetHeight(strong.view.bounds));
        for (UITouch *touch in touches) {
            CGPoint location=[touch locationInView:strong.view];
            auto key=(long)(uintptr_t)(__bridge void *)touch;
            strong->_game.finger(key,location.x*unit,location.y*unit,(int)phase);
        }
    };
    self.view=surface;
}
- (void)failure:(NSString *)message {
    UILabel *label=[[UILabel alloc] initWithFrame:CGRectInset(self.view.bounds,32,12)];
    label.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    label.textColor=UIColor.whiteColor; label.numberOfLines=0; label.textAlignment=NSTextAlignmentCenter;
    label.text=[@"Не удалось загрузить Кромку.\n" stringByAppendingString:message];
    [self.view addSubview:label];
}
- (AVAudioPlayer *)player:(NSString *)key {
    NSString *file=[_base stringByAppendingPathComponent:[key stringByAppendingPathExtension:@"wav"]];
    AVAudioPlayer *p=[[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:file] error:nil];
    [p prepareToPlay]; return p;
}
- (void)emit:(NSString *)sound {
    AVAudioPlayer *effect=_effects[sound];
    if (!effect) {
        effect=[self player:sound];
        if (!effect) return;
        _effects[sound]=effect;
    }
    effect.currentTime=0;
    [effect play];
}
- (void)loop:(NSString *)name speed:(float)rate {
    if (![_trackName isEqualToString:name]) {
        [_track stop]; _track=nil; _trackName=[name copy];
        if (name.length) {
            _track=[self player:name];
            _track.numberOfLoops=-1;
            _track.enableRate=[name isEqualToString:@"engine"];
            _track.volume=.7f;
            [_track play];
        }
    }
    if (_track.enableRate) _track.rate=.65f+1.23f*rate;
}
- (void)voice:(NSString *)phrase speaker:(int)speaker {
    [_reader stopSpeakingAtBoundary:AVSpeechBoundaryImmediate];
    if (!phrase.length) return;
    AVSpeechUtterance *line=[AVSpeechUtterance speechUtteranceWithString:phrase];
    AVSpeechSynthesisVoice *voice=[AVSpeechSynthesisVoice voiceWithLanguage:@"ru-RU"];
    if (!voice) return;
    if (speaker==1 || speaker==2) {
        AVSpeechSynthesisVoiceGender want=speaker==2?AVSpeechSynthesisVoiceGenderMale:AVSpeechSynthesisVoiceGenderFemale;
        for (AVSpeechSynthesisVoice *option in [AVSpeechSynthesisVoice speechVoices]) {
            if ([option.language hasPrefix:@"ru"] && option.gender==want) { voice=option; break; }
        }
    }
    line.voice=voice;
    line.rate=.47f;
    line.pitchMultiplier=speaker==2?.87f:speaker==1?1.06f:.98f;
    line.volume=.8f;
    [_reader speakUtterance:line];
}
- (void)persist:(NSString *)data {
    NSError *error=nil;
    if (!_saveURL || ![data writeToURL:_saveURL atomically:YES encoding:NSUTF8StringEncoding error:&error]) {
        _game.notify("Не удалось сохранить игру. Проверьте свободное место.");
        NSLog(@"Kromka save error: %@",error.localizedDescription);
    }
}
- (void)impact:(float)force { [_haptic impactOccurredWithIntensity:force]; }
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor=[UIColor colorWithRed:.03 green:.08 blue:.11 alpha:1];
    if (!_gl) { [self failure:@"Требуется поддержка OpenGL ES 3.0."];return; }
    [EAGLContext setCurrentContext:_gl];
    _effects=[NSMutableDictionary dictionary];
    _haptic=[[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleMedium];
    _reader=[AVSpeechSynthesizer new];
    [[AVAudioSession sharedInstance] setCategory:AVAudioSessionCategoryAmbient error:nil];
    [[AVAudioSession sharedInstance] setActive:YES error:nil];
    NSFileManager *fm=NSFileManager.defaultManager;
    NSURL *store=[fm URLForDirectory:NSApplicationSupportDirectory inDomain:NSUserDomainMask appropriateForURL:nil create:YES error:nil];
    _saveURL=[store URLByAppendingPathComponent:@"Life4.kr"];
    NSString *encoded=(_saveURL?[NSString stringWithContentsOfURL:_saveURL encoding:NSUTF8StringEncoding error:nil]:nil) ?: @"";
    _base=[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"Media"];
    __weak KRController *weakOwner=self;
    _game.host.save=[weakOwner](std::string value){ [weakOwner persist:KRString(value)]; };
    _game.host.buzz=[weakOwner](float force){ [weakOwner impact:force]; };
    _game.host.sound=[weakOwner](std::string name){ [weakOwner emit:KRString(name)]; };
    _game.host.say=[weakOwner](std::string text,int speaker){ [weakOwner voice:KRString(text) speaker:speaker]; };
    _game.host.loop=[weakOwner](std::string name,float speed){ [weakOwner loop:KRString(name) speed:speed]; };
    try {
        _game.start(std::string(_base.fileSystemRepresentation)+"/",std::string(encoded.UTF8String));
    } catch (const std::exception& e) {
        [self failure:[NSString stringWithUTF8String:e.what()]];
    }
}
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    if (_gl) self.view.contentScaleFactor=MIN(2.4,self.view.window.screen.scale ?: 2.0);
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    [self activateGame];
}
- (void)viewWillDisappear:(BOOL)animated {
    [self suspendGame];
    [super viewWillDisappear:animated];
}
- (void)activateGame {
    if (!_game.ready || _active || !self.isViewLoaded) return;
    _active=YES; _lastTime=0;
    _clock=[CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];
    _clock.preferredFramesPerSecond=60;
    [_clock addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}
- (void)suspendGame {
    if (!_active) return;
    _active=NO;
    [_clock invalidate]; _clock=nil;
    [_reader stopSpeakingAtBoundary:AVSpeechBoundaryImmediate];
    [_track stop]; _track=nil; _trackName=nil;
    for (AVAudioPlayer *p in _effects.allValues) [p stop];
    _game.clearInput();
    if (_game.started) _game.save();
    _game.pause();
    [EAGLContext setCurrentContext:_gl];glFinish();
}
- (void)tick:(CADisplayLink *)displayLink {
    if (_active && self.view.window) [(GLKView *)self.view display];
}
- (void)glkView:(GLKView *)view drawInRect:(CGRect)rect {
    if (!_game.ready||!_active||view.drawableWidth<1||view.drawableHeight<1) return;
    CFTimeInterval time=CACurrentMediaTime();
    float delta=_lastTime?(float)(time-_lastTime):1.f/60.f;_lastTime=time;
    UIEdgeInsets safe=view.safeAreaInsets;
    float scale=414.f/MAX(1.f,(float)CGRectGetHeight(view.bounds));
    _game.fit((int)view.drawableWidth,(int)view.drawableHeight,safe.left*scale,safe.right*scale,safe.bottom*scale);
    _game.frame(delta);
}
- (void)dealloc {
    [_clock invalidate];
    if (_gl) {
        [EAGLContext setCurrentContext:_gl];_game.finishGL();
        [EAGLContext setCurrentContext:nil];
    }
}
@end

@interface KRScene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic,strong) UIWindow *window;
@end
@implementation KRScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    if (![scene isKindOfClass:UIWindowScene.class]) return;
    self.window=[[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController=[KRController new];
    [self.window makeKeyAndVisible];
}
- (void)sceneWillResignActive:(UIScene *)scene { [(KRController *)self.window.rootViewController suspendGame]; }
- (void)sceneDidBecomeActive:(UIScene *)scene { [(KRController *)self.window.rootViewController activateGame]; }
- (void)sceneDidDisconnect:(UIScene *)scene { [(KRController *)self.window.rootViewController suspendGame]; }
@end

@interface KRApp : UIResponder <UIApplicationDelegate>
@end
@implementation KRApp
- (UISceneConfiguration *)application:(UIApplication *)application configurationForConnectingSceneSession:(UISceneSession *)connectingSceneSession options:(UISceneConnectionOptions *)options {
    UISceneConfiguration *config=[[UISceneConfiguration alloc] initWithName:@"Game" sessionRole:connectingSceneSession.role];
    config.delegateClass=KRScene.class;return config;
}
@end

int main(int argc,char *argv[]) {
    @autoreleasepool { return UIApplicationMain(argc,argv,nil,NSStringFromClass(KRApp.class)); }
}
