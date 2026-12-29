var newForeground = '';
var newBackground = '';
var newSeconds = '';
var lastForeground = '';
var lastBackground = '';
var lastSeconds = '';

function setControlStatus(message) {
    document.getElementById('controls-status').textContent = message;
}

function sendControl(path) {
    var request = new XMLHttpRequest();
    request.open('GET', path, true);
    request.onload = function () {
        if (request.status !== 200) setControlStatus('Wijziging niet opgeslagen.');
        else setControlStatus('');
    };
    request.onerror = function () { setControlStatus('Wijziging niet opgeslagen.'); };
    request.send();
}

function loadControls() {
    var request = new XMLHttpRequest();
    request.open('GET', '/getconfig', true);
    request.onload = function () {
        if (request.status !== 200) {
            setControlStatus('Instellingen konden niet worden geladen.');
            return;
        }
        try {
            var config = JSON.parse(request.responseText);
            lastForeground = newForeground = updateColor('foregroundColorButton', config.foregroundcolor);
            lastBackground = newBackground = updateColor('backgroundColorButton', config.backgroundcolor);
            lastSeconds = newSeconds = updateColor('secondsColorButton', config.secondscolor);
            document.getElementById('brightness').value = config.Brightness;
            document.getElementById('displaymode').selectedIndex = config.displaymode;
            document.getElementById('animspeed').value = config.animspeed;
            document.getElementById('nightmode').checked = config.nightmode;
            document.getElementById('quick-controls').disabled = false;
            setControlStatus('');
        } catch (error) {
            setControlStatus('Instellingen konden niet worden gelezen.');
            console.error(error);
        }
    };
    request.onerror = function () { setControlStatus('Instellingen konden niet worden geladen.'); };
    request.send();
}

document.addEventListener('DOMContentLoaded', function () {
    startLedPreview();
    document.getElementById('brightness').addEventListener('change', function () {
        sendControl('/setbrightness?value=' + this.value);
    });

    window.addEventListener('load', loadControls);
    document.getElementById('displaymode').addEventListener('change', function () {
        sendControl('/setmode?value=' + this.selectedIndex);
    });
    document.getElementById('animspeed').addEventListener('change', function () {
        sendControl('/setanimspeed?value=' + this.value);
    });
    document.getElementById('nightmode').addEventListener('change', function () {
        sendControl('/setnightmode?value=' + (this.checked ? 1 : 0));
    });
    setInterval(function () {
        if (!newForeground || !newBackground || !newSeconds) return;
        if (newForeground === lastForeground && newBackground === lastBackground && newSeconds === lastSeconds) return;
        lastForeground = newForeground;
        lastBackground = newBackground;
        lastSeconds = newSeconds;
        sendControl('/setcolor?bg=' + newBackground + '&fg=' + newForeground + '&s=' + newSeconds);
    }, 250);
});
