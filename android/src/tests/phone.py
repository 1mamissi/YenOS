"""Optional Playwright touch test for the standalone HTML. No external URLs requested."""
from pathlib import Path
import os
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[2]
with sync_playwright() as p:
    b=p.chromium.launch(executable_path=os.getenv('CHROME'),chromium_sandbox=True,args=['--disable-gpu'])
    page=b.new_page(viewport={'width':393,'height':840},is_mobile=True,has_touch=True)
    errors=[]
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.on('console',lambda x:errors.append(x.text[:170]) if x.type=='error' else None)
    page.goto((root/'YenOS-Lab-0.5.html').as_uri())
    def tap(x,y):
        box=page.locator('canvas').bounding_box()
        page.touchscreen.tap(box['x']+box['width']*x/432, box['y']+box['height']*y/864)
    def pic(n):page.screenshot(path=str(root/'build'/('phone-'+n+'.png')))
    def guest():
        return page.evaluate("Array.from(atob(localStorage.getItem('yen/0.2/store')||''),x=>x.charCodeAt(0))")
    def check():
        print('Errors',errors,'message',page.locator('#msg').text_content())
        assert not errors and not page.locator('#msg').is_visible()
    def visible():return page.locator('#web').is_visible()
    check();pic('desktop')
    def lang():return page.evaluate("document.documentElement.lang")
    assert lang()=='zh-Hans'
    tap(346,692);pic('zh')
    tap(315,304);pic('en');assert lang()=='en' and guest()[1537]==1
    tap(320,415);assert guest()[1536:1538]==[1,1]
    page.reload();assert lang()=='en'
    tap(346,692);tap(97,302);assert lang()=='zh-Hans'
    assert guest()[1536:1538]==[1,0]
    tap(90,413)
    page.reload();assert lang()=='zh-Hans'
    tap(379,25);pic('terminal')
    tap(379,25);tap(23,18);pic('quick');tap(384,95)
    tap(350,566);pic('calculator');tap(120,80)
    tap(215,690);pic('clock');tap(120,80)
    tap(85,565);tap(233,584);tap(109,580);tap(234,700);tap(345,190)
    assert bytes(guest()[:3])==b'YEN',guest()[:3]
    page.reload();tap(85,565);pic('saved')
    tap(215,833);tap(86,698);assert visible()
    page.fill("#addr","http://example.org")
    page.click('#go')
    assert 'HTTPS' in page.locator('#msg').text_content()
    page.reload();tap(85,699);assert visible();pic('browser')
    page.click('#demo')
    frame=page.frame_locator('#sheet iframe')
    frame.locator('button').click()
    assert frame.locator('h1').inner_text()=='山间晨光'
    frame.locator('input').fill('Sid 67')
    assert 'Sid 67' in frame.locator('output').inner_text()
    pic('web')
    tap(390,21);assert not visible();tap(370,26);assert visible()
    assert 'Sid 67' in frame.locator('output').inner_text()
    tap(120,78);assert page.locator('#sheet iframe').count()==0
    tap(85,699);assert visible()
    tap(120,78);assert not visible()
    tap(220,570);pic('files')
    with page.expect_file_chooser() as f:tap(323,210)
    f.value.set_files(root/'src/examples/Count.ypk')
    page.wait_for_timeout(150);tap(153,199);pic('install')
    assert bytes(guest()[2048:2058])==b'YPK1 COUNT'
    page.reload();tap(220,570);tap(145,708);tap(110,605);pic('example')
    tap(362,828);pic('overview');check()
    b.close()
