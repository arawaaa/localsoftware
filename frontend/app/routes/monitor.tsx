import { useEffect, useState } from 'react';
import { Box, Container, Paper, Stack, Table, TableBody, TableCell, TableContainer,
  TableHead, TableRow, Typography } from '@mui/material';

type Record = { time: number; tx: number; rx: number; hour: number };
const windowMs = 60_000;
const recordBytes = 28;
const units = ['B', 'KB', 'MB', 'GB', 'TB', 'PB', 'EB'];

function formatBytes(bytes: number) {
  const unit = Math.min(units.length - 1, Math.floor(Math.log2(Math.max(1, bytes)) / 10));
  return `${Number((bytes / 1024 ** unit).toFixed(2))} ${units[unit]}`;
}

function TrafficChart({ samples }: { samples: Record[] }) {
  const [hoverFraction, setHoverFraction] = useState<number | null>(null);
  const end = samples.at(-1)?.time;
  const peak = samples.reduce((max, sample) => Math.max(max, sample.tx, sample.rx), 1);
  const start = (end ?? 0) - windowMs;
  const x = (time: number) => (time - start) / windowMs * 600;
  const y = (rate: number) => 200 * (1 - rate / peak);
  let hovered: Record | undefined;
  if (hoverFraction !== null && samples.length) {
    const time = start + hoverFraction * windowMs;
    hovered = samples.reduce((nearest, sample) =>
      Math.abs(sample.time - time) < Math.abs(nearest.time - time) ? sample : nearest
    );
  }

  return (
    <Paper sx={{ p: 3, mb: 4 }}>
      <Typography variant="h5" component="h2">Live traffic</Typography>
      <Stack direction="row" spacing={3} sx={{ my: 2 }}>
        <Typography color="secondary">Upload (TX)</Typography>
        <Typography color="primary">Download (RX)</Typography>
      </Stack>
      <Box sx={{ display: 'grid', gridTemplateColumns: 'auto 1fr', gap: 1 }}>
        <Stack justifyContent="space-between" alignItems="end" sx={{ typography: 'caption' }}>
          <span>{formatBytes(peak)}/s</span><span>0 B/s</span>
        </Stack>
        <Box sx={{ position: 'relative', height: 220, borderLeft: 1, borderBottom: 1, borderColor: 'divider' }}>
          <svg width="100%" height="100%" viewBox="-1 -1 602 202" preserveAspectRatio="none"
            onPointerMove={event => {
              const { left, width } = event.currentTarget.getBoundingClientRect();
              setHoverFraction(((event.clientX - left) / width * 602 - 1) / 600);
            }}
            onPointerLeave={() => setHoverFraction(null)}
            onPointerCancel={() => setHoverFraction(null)}
            role="img" aria-label="Upload and download speeds over the last minute">
            {hovered && <line x1={x(hovered.time)} x2={x(hovered.time)} y1={0} y2={200}
              stroke="currentColor" strokeDasharray="3 3" opacity={0.5} />}
            {(['tx', 'rx'] as const).map(series => {
              const points = samples.map(sample =>
                `${x(sample.time)},${y(sample[series])}`
              );
              return (
                <Box component="g" key={series} sx={{ color: series === 'tx' ? 'secondary.main' : 'primary.main' }}>
                  <polyline points={points.length === 1 ? `${points[0]} ${points[0]}` : points.join(' ')}
                    fill="none" stroke="currentColor" strokeWidth={2} strokeLinecap="round" vectorEffect="non-scaling-stroke" />
                  {hovered && <circle cx={x(hovered.time)} cy={y(hovered[series])} r={3} fill="currentColor" />}
                </Box>
              );
            })}
          </svg>
          {hovered && (
            <Paper role="tooltip" elevation={4} sx={{
              position: 'absolute', top: 8, ...(x(hovered.time) < 300 ? { right: 8 } : { left: 8 }),
              pointerEvents: 'none', px: 1.5, py: 1, typography: 'body2',
            }}>
              {new Date(hovered.time).toLocaleTimeString()}
              <Box color="secondary.main">Upload: {formatBytes(hovered.tx)}/s</Box>
              <Box color="primary.main">Download: {formatBytes(hovered.rx)}/s</Box>
            </Paper>
          )}
        </Box>
        <Stack direction="row" justifyContent="space-between" sx={{ gridColumn: 2, typography: 'caption' }}>
          <span>{end === undefined ? '60 seconds ago' : new Date(start).toLocaleTimeString()}</span>
          <span>{end === undefined ? 'Now' : new Date(end).toLocaleTimeString()}</span>
        </Stack>
      </Box>
    </Paper>
  );
}

export default function Monitor() {
  const [status, setStatus] = useState('Connecting…');
  const [samples, setSamples] = useState<Record[]>([]);
  const [history, setHistory] = useState<Record[]>([]);

  useEffect(() => {
    const url = new URL('/', window.location.href);
    url.protocol = url.protocol === 'https:' ? 'wss:' : 'ws:';
    let socket: WebSocket;
    let retry: number;

    function connect() {
      let live = false;
      socket = new WebSocket(url);
      socket.binaryType = 'arraybuffer';
      socket.onopen = () => {
        setHistory([]);
        setSamples([]);
        setStatus('Connected. Syncing history…');
      };
      socket.onmessage = ({ data }) => {
        if (!(data instanceof ArrayBuffer)) return;
        const view = new DataView(data);
        if (!live && view.byteLength === 24 && view.getBigUint64(0, true) === 0xffffffffffffffffn) {
          live = true;
          setStatus('Live streaming');
          return;
        }
        if (!view.byteLength || view.byteLength % recordBytes !== 0) return;
        const records: Record[] = [];
        for (let offset = 0; offset < view.byteLength; offset += recordBytes) {
          records.push({
            time: Number(view.getBigUint64(offset, true)) / 1_000_000,
            tx: Number(view.getBigUint64(offset + 8, true)),
            rx: Number(view.getBigUint64(offset + 16, true)),
            hour: view.getUint32(offset + 24, true),
          });
        }
        if (live) {
          const cutoff = records[records.length - 1].time - windowMs;
          setSamples(previous => previous.concat(records).filter(sample => sample.time >= cutoff));
        } else {
          records.reverse();
          setHistory(previous => records.concat(previous));
        }
      };
      socket.onclose = () => {
        setStatus('Disconnected. Retrying…');
        retry = window.setTimeout(connect, 2000);
      };
    }
    connect();
    return () => {
      window.clearTimeout(retry);
      socket.onopen = socket.onmessage = socket.onclose = null;
      socket.close();
    };
  }, []);

  return (
    <Container maxWidth="lg" sx={{ mt: 15, mb: 8 }}>
      <Typography variant="h2" component="h1" gutterBottom>Server Network Monitor</Typography>
      <Typography role="status" color="text.secondary" sx={{ mb: 3 }}>{status}</Typography>
      <TrafficChart samples={samples} />
      <Typography variant="h5" component="h2" gutterBottom>Usage history</Typography>
      <TableContainer component={Paper}>
        <Table size="small" aria-label="Hourly and daily network usage">
          <TableHead><TableRow>
            <TableCell>Time / Date</TableCell><TableCell>Type</TableCell>
            <TableCell align="right">Sent (TX)</TableCell><TableCell align="right">Received (RX)</TableCell>
          </TableRow></TableHead>
          <TableBody>{history.map(record => {
            const date = new Date(record.time);
            const daily = record.hour === 24;
            return (
              <TableRow key={`${record.time}-${record.hour}`}>
                <TableCell>{daily ? date.toLocaleDateString() : date.toLocaleString()}</TableCell>
                <TableCell>{daily ? 'Daily' : `Hour ${record.hour}`}</TableCell>
                <TableCell align="right">{formatBytes(record.tx)}</TableCell>
                <TableCell align="right">{formatBytes(record.rx)}</TableCell>
              </TableRow>
            );
          })}</TableBody>
        </Table>
      </TableContainer>
    </Container>
  );
}
