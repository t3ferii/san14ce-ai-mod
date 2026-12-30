"""Layout stage 1 (user exception 2026-11-05): loader order and Previous-input loop prevention, with harmless mocks.

Order: SAN14_Layout.dll is initialized first, then the convenience module starts, then Layout publishes
the registered hooks. A missing or failing Layout never blocks the convenience module (UI features stay off).
Loop: a renamed copy of the loader sitting in the Previous-input slot must not recurse; the loader leaves
through the system DirectInput provider. Never loads the game."""
from pathlib import Path
import hashlib,json,shutil,subprocess,tempfile
p=Path(__file__).resolve().parents[1];binary=p/'build/development/loader_split'
folder=Path(tempfile.mkdtemp(prefix='layout_loader_verify_',dir=p/'build')).resolve()
checks=0
def ini(case,text='[groups]\r\ncombat=0\r\n'):
    (case/'AI_TacticsMod').mkdir()
    (case/'AI_TacticsMod'/'기능설정.ini').write_bytes(('﻿'+text).encode('utf-16-le'))
AI_OFF='[groups]\r\ncombat=0\r\nconvenience=0\r\nperformance=0\r\n'
EDITOR_ON='[scenario_editor]\r\nenabled=1\r\n'
try:
    # (name, layout dll or None, convenience present, expected convenience calls, expected order lines)
    cases=[('layout_first','LayoutMock.dll',True,1,['layout_init','convenience','layout_publish']),
           ('layout_missing',None,True,1,['convenience']),
           ('layout_initialize_fails','LayoutMockFail.dll',True,1,['layout_init','convenience']),
           ('layout_without_convenience','LayoutMock.dll',False,0,['layout_init'])]
    # 2026-12-02 user exception: SAN14_ScenarioEditor.dll loads after Layout ([scenario_editor] enabled, missing = 0) and
    # Layout publishes once when the editor is ready even if the AI modules are off or absent.
    # (name, layout dll, convenience present, expected convenience calls, expected order, ini text, editor dll)
    editor_cases=[('editor_with_ai','LayoutMock.dll',True,1,['layout_init','editor_init','convenience','layout_publish'],'[groups]\r\ncombat=0\r\n'+EDITOR_ON,'EditorMock.dll'),
           ('editor_alone_ai_off','LayoutMock.dll',False,0,['layout_init','editor_init','editor_alone','layout_publish'],AI_OFF+EDITOR_ON,'EditorMock.dll'),
           ('editor_without_convenience','LayoutMock.dll',False,0,['layout_init','editor_init','editor_alone','layout_publish'],'[groups]\r\ncombat=0\r\n'+EDITOR_ON,'EditorMock.dll'),
           # edui1228-16: the editor stands in only when nobody started the convenience module; one that started and failed may have hooks, an old editor has no such export
           ('convenience_without_start','LayoutMock.dll','LayoutMockConvenienceNoStart.dll',0,['layout_init','editor_init','editor_alone','layout_publish'],'[groups]\r\ncombat=0\r\n'+EDITOR_ON,'EditorMock.dll'),
           ('convenience_start_fails','LayoutMock.dll','LayoutMockConvenienceFail.dll',1,['layout_init','editor_init','convenience','layout_publish'],'[groups]\r\ncombat=0\r\n'+EDITOR_ON,'EditorMock.dll'),
           ('old_editor_without_convenience','LayoutMock.dll',False,0,['layout_init','editor_init','layout_publish'],'[groups]\r\ncombat=0\r\n'+EDITOR_ON,'EditorMockOld.dll'),
           ('no_editor_convenience_without_start','LayoutMock.dll','LayoutMockConvenienceNoStart.dll',0,['layout_init'],'[groups]\r\ncombat=0\r\n','EditorMock.dll'),
           ('failed_editor_without_convenience','LayoutMock.dll',False,0,['layout_init','editor_init'],'[groups]\r\ncombat=0\r\n'+EDITOR_ON,'EditorMockFail.dll'),
           ('editor_key_missing','LayoutMock.dll',True,1,['layout_init','convenience','layout_publish'],'[groups]\r\ncombat=0\r\n','EditorMock.dll'),
           ('editor_init_fails','LayoutMock.dll',False,0,['layout_init','editor_init'],AI_OFF+EDITOR_ON,'EditorMockFail.dll'),
           ('editor_without_layout',None,False,0,[],AI_OFF+EDITOR_ON,'EditorMock.dll'),
           ('editor_and_ai_off_key_missing','LayoutMock.dll',False,0,[],AI_OFF,'EditorMock.dll'),
           # 2026-12-04 standalone editor: a ready editor starts the convenience module with every AI group off (start menu line, ground
           # picture); a failed editor or the key off with the groups off still loads nothing more.
           ('editor_alone_ai_off_with_convenience','LayoutMock.dll',True,1,['layout_init','editor_init','convenience','layout_publish'],AI_OFF+EDITOR_ON,'EditorMock.dll'),
           ('editor_init_fails_ai_off_with_convenience','LayoutMock.dll',True,0,['layout_init','editor_init'],AI_OFF+EDITOR_ON,'EditorMockFail.dll'),
           ('editor_key_missing_ai_off_with_convenience','LayoutMock.dll',True,0,[],AI_OFF,'EditorMock.dll')]
    # 2026-12-12: SAN14_Host.dll (service broker) starts right after a ready Layout, before the editor and the AI modules; a missing or
    # failing Host changes nothing else, and without a ready Layout Host is never loaded.
    # (name, layout dll, convenience present, expected convenience calls, expected order, ini text, editor dll, host dll)
    host_cases=[('host_after_layout','LayoutMock.dll',True,1,['layout_init','host_init','convenience','layout_publish'],'[groups]\r\ncombat=0\r\n',None,'HostMock.dll'),
           ('host_before_editor','LayoutMock.dll',True,1,['layout_init','host_init','editor_init','convenience','layout_publish'],'[groups]\r\ncombat=0\r\n'+EDITOR_ON,'EditorMock.dll','HostMock.dll'),
           ('host_fails_editor_continues','LayoutMock.dll',False,0,['layout_init','host_init','editor_init','editor_alone','layout_publish'],AI_OFF+EDITOR_ON,'EditorMock.dll','HostMockFail.dll'),
           ('host_without_layout','LayoutMockFail.dll',True,1,['layout_init','convenience'],'[groups]\r\ncombat=0\r\n',None,'HostMock.dll'),
           ('host_ai_and_editor_off','LayoutMock.dll',False,0,[],AI_OFF,None,'HostMock.dll')]
    for name,layout,convenience,expected,order,text,editor,host in [c+('[groups]\r\ncombat=0\r\n',None,None) for c in cases]+[c+(None,) for c in editor_cases]+host_cases:
        case=folder/name;case.mkdir();ini(case,text)
        shutil.copy2(binary/'dinput8.dll',case/'dinput8.dll')
        if layout:shutil.copy2(binary/layout,case/'SAN14_Layout.dll')
        if editor:shutil.copy2(binary/editor,case/'SAN14_ScenarioEditor.dll')
        if host:shutil.copy2(binary/host,case/'SAN14_Host.dll')
        if convenience:shutil.copy2(binary/(convenience if isinstance(convenience,str) else 'LayoutMockConvenience.dll'),case/'SAN14_Convenience.dll')
        run=subprocess.run([str(binary/'loader_fixture.exe'),str(case/'dinput8.dll'),str(expected)],cwd=case,capture_output=True,timeout=20)
        assert run.returncode==0,(name,run.stdout.decode('utf-8',errors='replace'),run.stderr.decode('utf-8',errors='replace'))
        checks+=json.loads(run.stdout)['checks']
        log=case/'layout_order.log'
        lines=log.read_text(encoding='ascii').split() if log.exists() else []
        assert lines==order,(name,lines,order);checks+=1
    # 리팩토링 2단계 (2026-12-14): feature packages named in AI_TacticsMod\load_list.ini ([packages] name=1/0, src/load_list.h) load in
    # list order after Host and the editor, right before Convenience starts; off, refused and failing lines never stop the rest; without
    # a starting Convenience or a ready Layout no package loads; no load_list.ini = the cases above.
    # (name, layout dll, convenience present, expected convenience calls, expected order, load_list text, {file: mock dll})
    G='[groups]\r\ncombat=0\r\n'
    package_cases=[('packages_before_convenience','LayoutMock.dll',True,1,
                    ['layout_init','host_init','package:SAN14F_b.dll','package:SAN14F_a.dll','convenience','layout_publish'],
                    '[packages]\r\nSAN14F_b.dll=1\r\nSAN14F_a.dll=1\r\nSAN14F_off.dll=0\r\n',
                    {'SAN14F_a.dll':'PackageMock.dll','SAN14F_b.dll':'PackageMock.dll','SAN14F_off.dll':'PackageMock.dll'}),
                   ('package_failures_continue','LayoutMock.dll',True,1,
                    ['layout_init','host_init','package_fail:SAN14F_f.dll','package:SAN14F_ok.dll','convenience','layout_publish'],
                    '[packages]\r\nSAN14F_missing.dll=1\r\nSAN14F_nodesc.dll=1\r\nSAN14F_f.dll=1\r\nSAN14F_ok.dll=1\r\nSAN14F_ok.dll=1\r\n',
                    {'SAN14F_nodesc.dll':'PackageMockNoDesc.dll','SAN14F_f.dll':'PackageMockFail.dll','SAN14F_ok.dll':'PackageMock.dll'}),
                   ('package_refused_names','LayoutMock.dll',True,1,['layout_init','host_init','convenience','layout_publish'],
                    '[packages]\r\nsub\\SAN14F_a.dll=1\r\nSAN14_Extra.dll=1\r\nSAN14F_a.dll=yes\r\n',
                    {'SAN14F_a.dll':'PackageMock.dll','SAN14_Extra.dll':'PackageMock.dll'}),
                   ('packages_without_convenience','LayoutMock.dll',False,0,['layout_init','host_init'],
                    '[packages]\r\nSAN14F_a.dll=1\r\n',{'SAN14F_a.dll':'PackageMock.dll'}),
                   ('packages_without_layout','LayoutMockFail.dll',True,1,['layout_init','convenience'],
                    '[packages]\r\nSAN14F_a.dll=1\r\n',{'SAN14F_a.dll':'PackageMock.dll'}),
                   ('packages_list_without_section','LayoutMock.dll',True,1,['layout_init','host_init','convenience','layout_publish'],
                    '[other]\r\nSAN14F_a.dll=1\r\n',{'SAN14F_a.dll':'PackageMock.dll'})]
    for name,layout,convenience,expected,order,listing,packages in package_cases:
        case=folder/name;case.mkdir();ini(case,G)
        (case/'AI_TacticsMod'/'load_list.ini').write_bytes(('\ufeff'+listing).encode('utf-16-le'))
        shutil.copy2(binary/'dinput8.dll',case/'dinput8.dll');shutil.copy2(binary/'HostMock.dll',case/'SAN14_Host.dll')
        shutil.copy2(binary/layout,case/'SAN14_Layout.dll')
        if convenience:shutil.copy2(binary/'LayoutMockConvenience.dll',case/'SAN14_Convenience.dll')
        (case/'sub').mkdir();shutil.copy2(binary/'PackageMock.dll',case/'sub'/'SAN14F_a.dll')
        for file,mock in packages.items():shutil.copy2(binary/mock,case/file)
        run=subprocess.run([str(binary/'loader_fixture.exe'),str(case/'dinput8.dll'),str(expected)],cwd=case,capture_output=True,timeout=20)
        assert run.returncode==0,(name,run.stdout.decode('utf-8',errors='replace'),run.stderr.decode('utf-8',errors='replace'))
        checks+=json.loads(run.stdout)['checks']
        log=case/'layout_order.log'
        lines=log.read_text(encoding='ascii').split() if log.exists() else []
        assert lines==order,(name,lines,order);checks+=1
    # Previous-input loop: the Previous slot holds a copy of this very loader.
    case=folder/'previous_is_self';case.mkdir();ini(case)
    # The Previous provider is looked up next to the host EXE, so the fixture EXE runs from this folder.
    shutil.copy2(binary/'dinput8.dll',case/'dinput8.dll');shutil.copy2(binary/'dinput8.dll',case/'SAN14_AI_PreviousInput.dll')
    shutil.copy2(binary/'loader_fixture.exe',case/'loader_fixture.exe')
    run=subprocess.run([str(case/'loader_fixture.exe'),str(case/'dinput8.dll'),'0'],cwd=case,capture_output=True,timeout=20)
    assert run.returncode==0,('previous_is_self',run.stdout.decode('utf-8',errors='replace'),run.stderr.decode('utf-8',errors='replace'))
    checks+=json.loads(run.stdout)['checks']
    record=dict(status='layout_loader_fixture_passed',checks=checks,cases=[c[0] for c in cases+editor_cases+host_cases+package_cases]+['previous_is_self'],
                loader_sha256=hashlib.sha256((binary/'dinput8.dll').read_bytes()).hexdigest(),gameplay_verified=False)
    (p/'build/layout_loader_fixture.json').write_text(json.dumps(record,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(record))
finally:
    assert folder.is_relative_to((p/'build').resolve()) and folder.name.startswith('layout_loader_verify_')
    shutil.rmtree(folder)
