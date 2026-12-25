var currentDirectory = '/';
var filesBusy = false;
var filesList = document.getElementById('files-list');
var filesStatus = document.getElementById('files-status');
var filesParent = document.getElementById('files-parent');
var filesRefresh = document.getElementById('files-refresh');

function setFilesBusy(busy) {
    filesBusy = busy;
    filesParent.disabled = busy;
    filesRefresh.disabled = busy;
    filesList.querySelectorAll('button').forEach(function (button) { button.disabled = busy; });
}

async function fileRequest(url, options) {
    var response = await fetch(url, options);
    if (!response.ok) throw new Error(await response.text() || 'Onbekende fout.');
    return response;
}

function filePath(name) {
    return (currentDirectory === '/' ? '/' : currentDirectory + '/') + name;
}

function fileButton(text, action) {
    var button = document.createElement('button');
    button.type = 'button';
    button.className = 'file-action';
    button.textContent = text;
    button.addEventListener('click', action);
    return button;
}

async function loadFiles(directory, message) {
    if (filesBusy) return;
    setFilesBusy(true);
    filesStatus.textContent = 'Bestanden laden...';
    try {
        var response = await fileRequest('/api/files?dir=' + encodeURIComponent(directory), { cache: 'no-store' });
        var entries = await response.json();
        currentDirectory = directory;
        document.getElementById('files-path').textContent = directory;
        filesParent.hidden = directory === '/';
        filesList.replaceChildren();
        entries.sort(function (a, b) {
            return Number(b.directory) - Number(a.directory) || a.name.localeCompare(b.name);
        });
        entries.forEach(function (entry) {
            var row = document.createElement('li');
            row.className = 'file-row';
            var info = document.createElement('div');
            info.className = 'file-info';
            if (entry.directory) {
                var folder = fileButton(entry.name + '/', function () { loadFiles(filePath(entry.name)); });
                folder.classList.add('file-name');
                info.appendChild(folder);
            } else {
                var name = document.createElement('a');
                name.className = 'file-name';
                name.textContent = entry.name;
                name.href = '/file-preview' + filePath(entry.name).split('/').map(encodeURIComponent).join('/');
                var size = document.createElement('span');
                size.className = 'file-size';
                size.textContent = entry.size + ' bytes';
                info.append(name, size);
            }
            row.appendChild(info);
            if (!entry.directory) {
                var actions = document.createElement('div');
                actions.className = 'file-actions';
                var download = document.createElement('a');
                download.className = 'file-action';
                download.textContent = 'Downloaden';
                download.href = '/api/files/download?path=' + encodeURIComponent(filePath(entry.name));
                download.download = entry.name;
                actions.appendChild(download);
                actions.appendChild(fileButton('Hernoemen', function () {
                    var newName = prompt('Nieuwe bestandsnaam:', entry.name);
                    if (newName === null || newName === entry.name) return;
                    if (!newName || newName === '.' || newName === '..' || /[\/\\\x00-\x1f\x7f]/.test(newName)) {
                        filesStatus.textContent = 'Ongeldige bestandsnaam.';
                        return;
                    }
                    changeFile('/api/files/rename', { path: filePath(entry.name), name: newName }, 'Bestand hernoemd.');
                }));
                actions.appendChild(fileButton('Verwijderen', function () {
                    if (confirm('Bestand "' + entry.name + '" verwijderen? Dit kan niet ongedaan worden gemaakt.')) {
                        changeFile('/api/files/delete', { path: filePath(entry.name) }, 'Bestand verwijderd.');
                    }
                }));
                row.appendChild(actions);
            }
            filesList.appendChild(row);
        });
        filesStatus.textContent = message || (entries.length ? '' : 'Deze map is leeg.');
    } catch (error) {
        filesStatus.textContent = 'Bestanden konden niet worden geladen: ' + error.message;
    } finally {
        setFilesBusy(false);
    }
}

async function changeFile(url, values, message) {
    if (filesBusy) return;
    setFilesBusy(true);
    filesStatus.textContent = 'Wijziging uitvoeren...';
    try {
        await fileRequest(url, { method: 'POST', body: new URLSearchParams(values) });
    } catch (error) {
        filesStatus.textContent = 'Wijziging mislukt: ' + error.message;
        setFilesBusy(false);
        return;
    }
    setFilesBusy(false);
    await loadFiles(currentDirectory, message);
}

filesParent.addEventListener('click', function () {
    var parent = currentDirectory.slice(0, currentDirectory.lastIndexOf('/')) || '/';
    loadFiles(parent);
});
filesRefresh.addEventListener('click', function () { loadFiles(currentDirectory); });
loadFiles(currentDirectory);
