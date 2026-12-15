from pathlib import Path
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch(headless=True)
    t=b.new_page()
    t.goto(Path('Crew.html').resolve().as_uri())
    t.select_option('#member','3')
    t.select_option('#order',index=2)
    t.check('#items')
    t.check('#critical')
    assert 'Requests a tonic' in t.inner_text('#report')
    t.uncheck('#supply')
    assert 'Intercepts' in t.inner_text('#report')
    t.select_option('#member','0')
    t.click('#save')
    t.click('#reset')
    t.reload()
    t.click('#restore')
    assert t.locator('strong').all_text_contents()==['Oddny Thrane','Plunder','Bramble']
    for w in [390,1280]:
        t.set_viewport_size({'width':w,'height':850})
        assert t.evaluate('document.documentElement.scrollWidth<=innerWidth')
    print(t.evaluate('localStorage.getItem(key)'))
    b.close()
